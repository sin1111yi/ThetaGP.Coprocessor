/**
 * This file is a part of ThetaGP.
 *
 * ThetaGP is free software: you can redistribute it
 * and/or modify it under the terms of the GNU General
 * Public License as published by the Free Software
 * Foundation, either version 3 of the License, or (at your
 * option) any later version.
 *
 * ThetaGP is distributed in the hope that it will be
 * useful, but WITHOUT ANY WARRANTY; without even the
 * implied warranty of MERCHANTABILITY or FITNESS FOR A
 * PARTICULAR PURPOSE. See the GNU General Public License
 * for more details.
 *
 * You should have received a copy of the GNU General Public
 * License along with this program.
 *
 * If not, see <https://www.gnu.org/licenses/>.
 */

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "lvgl.h"
#include "ui/menu.h"
#include "ui/model.h"
#include "ui/profile/profile_data.h"
#include "ui/settings.h"
#include "ui/theme.h"
#include "ui/widgets/column.h"
#include "ui/widgets/dialog.h"
#include "ui/widgets/indexed_label.h"
#include "ui/widgets/selector.h"

namespace {

using namespace ThetaGP::Ui;

uint32_t s_now;
int s_checks;
int s_failed;

uint32_t tick() { return s_now; }

void flush(lv_display_t *display, const lv_area_t *, uint8_t *) {
  lv_display_flush_ready(display);
}

void check(bool condition, const char *description) {
  ++s_checks;
  if (!condition) {
    ++s_failed;
    std::printf("ui: FAIL %s\n", description);
  }
}

void settle() {
  for (int i = 0; i < 60; ++i) {
    s_now += 10;
    lv_timer_handler();
  }
}

bool contains(lv_obj_t *root, const char *text) {
  if (lv_obj_check_type(root, &lv_label_class) &&
      std::strcmp(lv_label_get_text(root), text) == 0) {
    return true;
  }
  const uint32_t count = lv_obj_get_child_count(root);
  // An indexed label is three adjacent labels: prefix, number, suffix.
  if (count == 3) {
    lv_obj_t *parts[3] = {lv_obj_get_child(root, 0),
                          lv_obj_get_child(root, 1),
                          lv_obj_get_child(root, 2)};
    if (lv_obj_check_type(parts[0], &lv_label_class) &&
        lv_obj_check_type(parts[1], &lv_label_class) &&
        lv_obj_check_type(parts[2], &lv_label_class)) {
      char joined[256];
      std::snprintf(joined, sizeof joined, "%s%s%s",
          lv_label_get_text(parts[0]), lv_label_get_text(parts[1]),
          lv_label_get_text(parts[2]));
      if (std::strcmp(joined, text) == 0) {
        return true;
      }
    }
  }
  for (uint32_t i = 0; i < count; ++i) {
    if (contains(lv_obj_get_child(root, i), text)) {
      return true;
    }
  }
  return false;
}

bool labelsUseFont(lv_obj_t *root, const lv_font_t *font) {
  if (lv_obj_check_type(root, &lv_label_class) &&
      lv_obj_get_style_text_font(root, LV_PART_MAIN) != font) {
    return false;
  }
  for (uint32_t i = 0; i < lv_obj_get_child_count(root); ++i) {
    if (!labelsUseFont(lv_obj_get_child(root, i), font)) {
      return false;
    }
  }
  return true;
}

lv_obj_t *findLabel(lv_obj_t *root, const char *text) {
  if (lv_obj_check_type(root, &lv_label_class) &&
      std::strcmp(lv_label_get_text(root), text) == 0) {
    return root;
  }
  for (uint32_t i = 0; i < lv_obj_get_child_count(root); ++i) {
    if (lv_obj_t *label = findLabel(lv_obj_get_child(root, i), text)) {
      return label;
    }
  }
  return nullptr;
}

void columnChecks(lv_obj_t *root) {
  const int pitches[] = {24, 30};
  for (int pitch : pitches) {
    Cards::Column column;
    column.build(root, 0, 0, 215, pitch);
    const Cards::Line lines[] = {{"NAME", "Main"}, {"MAPPING", LV_SYMBOL_RIGHT}};
    column.fill(lines, 2, 0);
    column.focus(0);
    lv_obj_update_layout(root);
    lv_obj_t *window = lv_obj_get_child(root, -1);
    lv_obj_t *list = lv_obj_get_child(window, 0);
    for (int row = 0; row < 2; ++row) {
      lv_obj_t *card = lv_obj_get_child(list, row);
      check(lv_obj_get_style_border_width(card, LV_PART_MAIN) == 0,
            "parameter rows have no border, focused or unfocused");
      for (int part = 0; part < 2; ++part) {
        lv_obj_t *label = lv_obj_get_child(card, part);
        const int top = lv_obj_get_y(label);
        const int bottom = lv_obj_get_height(card) - top -
                           lv_obj_get_height(label);
        check(std::abs(top - bottom) <= 1 && top >= 2 && bottom >= 2,
              "parameter names and values are vertically centred with padding");
      }
    }
    column.drop();
    lv_obj_clean(root);
  }
}

bool hasNavigationHint(lv_obj_t *root) {
  if (lv_obj_check_type(root, &lv_label_class)) {
    const char *text = lv_label_get_text(root);
    if (std::strstr(text, "Back") || std::strstr(text, "Move ") ||
        std::strstr(text, "Confirm /")) {
      return true;
    }
  }
  for (uint32_t i = 0; i < lv_obj_get_child_count(root); ++i) {
    if (hasNavigationHint(lv_obj_get_child(root, i))) {
      return true;
    }
  }
  return false;
}

bool hasOrangeBorder(lv_obj_t *root) {
  if (lv_obj_get_style_border_width(root, LV_PART_MAIN) > 0 &&
      lv_color_eq(lv_obj_get_style_border_color(root, LV_PART_MAIN),
                   Theme::colour(Theme::ACCENT))) {
    return true;
  }
  for (uint32_t i = 0; i < lv_obj_get_child_count(root); ++i) {
    if (hasOrangeBorder(lv_obj_get_child(root, i))) {
      return true;
    }
  }
  return false;
}

bool hasPositionFraction(lv_obj_t *root) {
  if (lv_obj_check_type(root, &lv_label_class)) {
    unsigned position, count;
    char trailing;
    if (std::sscanf(lv_label_get_text(root), "%u/%u%c",
                     &position, &count, &trailing) == 2) {
      return true;
    }
  }
  for (uint32_t i = 0; i < lv_obj_get_child_count(root); ++i) {
    if (hasPositionFraction(lv_obj_get_child(root, i))) {
      return true;
    }
  }
  return false;
}

lv_obj_t *dialogPositionTrack(lv_obj_t *root) {
  if (lv_obj_get_width(root) == 2 && lv_obj_get_height(root) == 76 &&
      lv_obj_get_child_count(root) == 1) {
    return root;
  }
  for (uint32_t i = 0; i < lv_obj_get_child_count(root); ++i) {
    if (lv_obj_t *track = dialogPositionTrack(lv_obj_get_child(root, i))) {
      return track;
    }
  }
  return nullptr;
}

bool dialogThumbAt(lv_obj_t *root, int offset) {
  lv_obj_update_layout(root);
  lv_obj_t *track = dialogPositionTrack(root);
  return track && lv_obj_get_y(lv_obj_get_child(track, 0)) == offset;
}

void indexedLabelChecks(lv_obj_t *root) {
  Widgets::IndexedLabel label;
  label.build(root, 0, 0, 156, 24);
  {
    char name[] = "BTN15";
    label.set(name);
    name[0] = 'X';
  }
  label.style(true);
  lv_obj_update_layout(root);
  lv_obj_t *container = lv_obj_get_child(root, -1);
  lv_obj_t *prefix = lv_obj_get_child(container, 0);
  lv_obj_t *number = lv_obj_get_child(container, 1);
  check(contains(root, "BTN15"), "indexed label owns uppercase text");
  check(lv_obj_get_style_text_font(prefix, LV_PART_MAIN) ==
            &lv_font_montserrat_14 &&
        lv_obj_get_style_text_font(number, LV_PART_MAIN) ==
            &lv_font_montserrat_20,
        "indexed label distinguishes word and number by size");
  check(lv_color_eq(lv_obj_get_style_text_color(prefix, LV_PART_MAIN),
                     Theme::colour(Theme::TEXT)) &&
        lv_color_eq(lv_obj_get_style_text_color(number, LV_PART_MAIN),
                     Theme::colour(Theme::ACCENT)),
        "indexed label reserves orange for the number");
  const auto baseline = [](lv_obj_t *part) {
    const lv_font_t *font = lv_obj_get_style_text_font(part, LV_PART_MAIN);
    return lv_obj_get_y(part) + font->line_height - font->base_line;
  };
  check(baseline(prefix) == baseline(number),
        "word and number share the same baseline");
  check(lv_obj_get_x(number) == lv_obj_get_width(prefix),
        "word and number are adjacent without an inserted space");
  label.set("BTN0 / Target");
  check(contains(root, "BTN0 / Target"),
        "indexed label preserves the popup title suffix");
  label.style(false, false, false);
  check(lv_color_eq(lv_obj_get_style_text_color(number, LV_PART_MAIN),
                     Theme::colour(Theme::MUTED)),
        "disabled index does not use orange emphasis");
  label.set("Options");
  check(contains(root, "Options") && !contains(root, "0"),
        "plain labels do not retain a previous index");
  label.drop();
  lv_obj_clean(root);
}

void selectorChecks(lv_obj_t *root) {
  lv_obj_t *window = lv_obj_create(root);
  lv_obj_remove_style_all(window);
  lv_obj_set_size(window, 186, 108);
  Widgets::Selector selector;
  {
    char first[] = "BTN0";
    const char *labels[] = {first, "BTN1", "BTN2"};
    selector.build(window, 0, 0, 186, 108, labels, 3, 0);
    first[0] = 'X';
  }
  check(contains(window, "BTN0"), "selector owns input labels");
  check(!hasOrangeBorder(window), "selector has no orange focus outline");
  selector.select(2, true);
  s_now += 30;
  lv_timer_handler();
  selector.select(1, true);
  settle();
  // window -> viewport -> list -> label; the selected row is centred.
  lv_obj_t *viewport = lv_obj_get_child(window, 0);
  lv_obj_t *list = lv_obj_get_child(viewport, -1);
  check(lv_obj_get_y(list) == 3,
        "interrupted selector spring settles on latest selection");
  selector.select(UINT8_MAX, false);
  lv_obj_update_layout(window);
  check(lv_obj_get_y(list) == -31, "selector clamps at final input");
  selector.select(0, true);
  selector.drop();
  lv_obj_delete(window);
  settle();
  check(lv_anim_count_running() == 0,
        "dropping a scrolling selector stops its animation");
  selector.build(root, 0, 0, 186, 108, nullptr, 0, 0);
  selector.select(0, true);
  selector.drop();
  lv_obj_clean(root);
}

void modalChecks(lv_obj_t *root) {
  Widgets::Dialog dialog;
  dialog.open(root);
  lv_obj_update_layout(root);
  lv_obj_t *overlay = lv_obj_get_child(root, -1);
  lv_obj_t *window = lv_obj_get_child(overlay, 0);
  check(lv_obj_get_width(window) == 304 && lv_obj_get_height(window) == 112,
        "dialog is 80 percent of its original width and height");
  check(lv_obj_get_x(window) == (lv_obj_get_width(root) - 304) / 2 &&
        lv_obj_get_y(window) == (lv_obj_get_height(root) - 112) / 2,
        "smaller dialog preserves the parent window centre");
  {
    char label[] = "Copied label";
    Widgets::DialogRow rows[] = {
        {7, label, "", true}, {19, "Disabled", "", false, false}};
    dialog.show({"Choice", "Scope", rows, 2});
    label[0] = 'X';
  }
  check(!hasPositionFraction(root), "dialog replaces numeric position counter");
  check(labelsUseFont(overlay, &lv_font_montserrat_12),
        "dialog title and list use smaller 12px type");
  check(dialogThumbAt(root, 0), "dialog position thumb starts at top");
  dialog.move(1);
  check(dialogThumbAt(root, 64), "short list thumb follows the final option");
  check(contains(root, "Copied label"), "dialog owns supplied text");
  check(dialog.selectedId() == 19, "stable row IDs survive movement");
  check(!dialog.canAccept(), "disabled choices cannot be accepted");
  dialog.move(-100);
  check(dialogThumbAt(root, 0), "thumb returns to the first option");
  check(dialog.selectedId() == 7, "selection clamps at beginning");
  check(dialog.canAccept(), "enabled choices can be accepted");
  check(!hasNavigationHint(root), "dialog has no navigation footer");

  Widgets::DialogRow many[16];
  for (uint16_t i = 0; i < 16; ++i) {
    many[i] = {i, Settings::keyName((uint8_t)i)};
  }
  dialog.show({"Long list", "", many, 16, 15});
  check(contains(root, "DN"), "long list scrolls to final item");
  check(dialogThumbAt(root, 64), "long list thumb reaches bottom");
  dialog.move(-8);
  check(dialogThumbAt(root, 29), "thumb follows an intermediate selection");
  check(!hasPositionFraction(root), "scrolled list has no position fraction");
  check(!hasOrangeBorder(root), "position bar does not add orange outlines");
  dialog.move(100);
  check(dialog.selectedId() == 15, "selection clamps at end");
  dialog.show({"Empty"});
  check(!dialog.canAccept(), "empty list is not selectable");
  lv_obj_update_layout(root);
  check(!dialogPositionTrack(root) && !hasPositionFraction(root),
        "empty list has no position indicator");
  dialog.show({"Single option", "", many, 1});
  lv_obj_update_layout(root);
  check(!dialogPositionTrack(root), "single option needs no position bar");

  Widgets::DialogSpec number{"Brightness"};
  number.kind = Widgets::DialogKind::Number;
  number.value = 50;
  dialog.show(number);
  lv_obj_update_layout(root);
  check(!dialogPositionTrack(root), "number editor keeps its own value bar");
  dialog.move(100);
  check(dialog.value() == 100, "number clamps at maximum");
  dialog.move(-100);
  check(dialog.value() == 0, "number clamps at minimum");

  Widgets::DialogSpec confirmation{"Reset?"};
  confirmation.kind = Widgets::DialogKind::Confirm;
  confirmation.message = "Reset the preview?";
  dialog.show(confirmation);
  lv_obj_update_layout(root);
  check(!dialogPositionTrack(root), "confirmation has no list position bar");
  check(dialog.selected() == 0, "confirmation defaults to cancel");
  dialog.move(1);
  check(dialog.selected() == 1, "confirmation can select accept");
  dialog.close();
  check(!dialog.isOpen(), "modal closes cleanly");
}

void editorChecks(lv_obj_t *root) {
  Settings::Editor editor;
  const int original = Settings::value(1, 0);
  editor.open(root, 1, "Main", 0);
  editor.move(1);
  check(Settings::value(1, 0) == original,
        "moving a choice does not modify its draft");
  editor.back();
  check(!editor.isOpen() && Settings::value(1, 0) == original,
        "cancel discards choice");
  editor.open(root, 1, "Main", 0);
  editor.move(1);
  editor.accept();
  check(!editor.isOpen() && Settings::value(1, 0) == 1,
        "confirm commits the selected draft");
  check(Settings::value(2, 0) == 0, "profile drafts are independent");
  check(!model().link && model().report_hz == 8000,
        "preview changes do not change reported board state");

  editor.open(root, 1, "Main", 1);
  editor.move(2);
  editor.back();
  check(Settings::value(1, 1) == 50, "numeric cancel discards changes");
  editor.open(root, 1, "Main", 1);
  editor.move(2);
  editor.accept();
  check(Settings::value(1, 1) == 60, "numeric confirmation commits draft");

  editor.open(root, 0, "Default", 1);
  editor.move(1);
  check(contains(root, "50%"), "read-only number cannot be adjusted");
  editor.accept();
  check(Settings::value(0, 1) == 50, "default profile remains read-only");
  editor.close();
  editor.open(root, 1, "Main");
  editor.move(2);
  editor.accept();
  editor.move(1);
  editor.back();
  check(editor.isOpen() && Settings::value(1, 2) == 0,
        "nested cancel restores settings list without committing");
  editor.accept();
  check(contains(root, "Up priority"),
        "return to list preserves selected setting");
  editor.back();
  editor.back();
  check(!editor.isOpen(), "back closes the parent settings list");

  Settings::MappingEditor mapping;
  mapping.open(root, 1, 0);
  check(contains(root, "BTN0 / Target"),
        "target editor identifies its source by input index");
  mapping.move(15);
  mapping.back();
  check(Settings::mapping(1, 0) == 0, "mapping cancel discards selection");
  mapping.open(root, 1, 0);
  mapping.move(15);
  mapping.accept();
  check(Settings::mapping(1, 0) == 15, "mapping confirms a scrolled target");
  check(Settings::mapping(2, 0) == 0, "mapping drafts are profile scoped");
  mapping.open(root, 1);
  check(contains(root, "BTN0"), "profile mapping uses input indices");
  check(labelsUseFont(lv_obj_get_child(root, -1), &lv_font_montserrat_12),
        "indexed mapping rows also use compact dialog typography");
  mapping.move(15);
  check(contains(root, "BTN15"), "profile input list scrolls to last slot");
  mapping.accept();
  check(contains(root, "BTN15 / Target"), "last input opens its target");
  mapping.move(-15);
  mapping.back();
  check(Settings::mapping(1, 15) == 15,
        "nested mapping cancel preserves target");
  mapping.back();

  mapping.open(root, 0, 0);
  mapping.move(1);
  mapping.accept();
  check(Settings::mapping(0, 0) == 0 && contains(root, "Read-only"),
        "default mapping remains read-only without hint footer");
  mapping.close();

  const int fourth = Settings::value(4, 1);
  editor.open(root, UINT8_MAX, "Unavailable", 1);
  editor.move(1);
  editor.accept();
  editor.close();
  check(Settings::value(4, 1) == fourth,
        "unsupported scope does not alias another profile");
}

void navigationChecks(lv_obj_t *root) {
  Menu::init();
  for (int i = 0; i < 6; ++i) {
    settle();
  }
  check(!hasNavigationHint(root), "Home has no navigation footer");
  Menu::next();
  settle();
  Menu::enter();
  check(Menu::screen().page == Menu::PageId::Options, "open Options");
  check(!hasNavigationHint(root), "Options has no navigation footer");
  Menu::enter();
  Menu::prev();
  Menu::setLink(true);
  settle();
  check(contains(root, "Input mode") && contains(root, "Gamepad"),
        "model refresh keeps modal open");
  Menu::enter();
  check(Settings::value(1, 0) == 0,
        "model refresh preserves pending selection");
  Menu::back();
  check(Menu::screen().page == Menu::PageId::Menu, "leave Options");
  Menu::next();
  settle();
  Menu::enter();
  check(Menu::screen().page == Menu::PageId::Mapping, "open Mapping");
  check(contains(root, "BTN0") && contains(root, "1/16"),
        "mapping starts at zero-based input index");
  check(!hasNavigationHint(root), "Mapping has no navigation footer");
  Menu::prev();
  check(Menu::screen().item == 0, "mapping stops at first input");
  for (int i = 0; i < 20; ++i) {
    Menu::next();
  }
  settle();
  check(Menu::screen().item == 15 && contains(root, "16/16"),
        "mapping scrolls to and stops at last input");
  Menu::enter();
  check(contains(root, "BTN15 / Target"),
        "mapping edits the focused source after scrolling");
  Menu::next();
  Menu::back();
  check(Menu::screen().page == Menu::PageId::Mapping &&
        Menu::screen().item == 15,
        "mapping cancel restores parent page");
  Menu::enter();
  Menu::prev();
  Menu::setReportHz(2000);
  Menu::enter();
  check(Settings::mapping(1, 15) == 14 && Menu::screen().item == 15,
        "refresh and confirmation update only the selected source slot");
  check(Settings::mapping(1, 0) == 15 && contains(root, "UP"),
        "target details refresh without modifying another source");
  Menu::prev();
  Menu::next();
  Menu::back();
  settle();
  Menu::next();
  settle();
  Menu::enter();
  check(Menu::screen().page == Menu::PageId::Profiles, "open Profiles");
  check(contains(root, "NAME") && contains(root, "STATE") &&
        contains(root, "MAPPING") && contains(root, "OPTIONS"),
        "profile menu field names are uppercase");
  check(contains(root, LV_SYMBOL_RIGHT) && !contains(root, "View >") &&
        !contains(root, "Preview >"),
        "profile submenu entries show only a chevron");
  check(!contains(root, "Browse / Preview"),
        "profile header has no browse or preview caption");
  check(!hasNavigationHint(root), "Profiles has no navigation footer");
  check(!hasOrangeBorder(root), "profile cards have no orange outlines");
  Menu::next();
  settle();
  Menu::enter();
  check(contains(root, "Main") && contains(root, "In use") &&
        contains(root, LV_SYMBOL_RIGHT) && !contains(root, "Preview >"),
        "editable profile keeps actual values and arrow-only submenu entries");
  Menu::next();
  Menu::next();
  Menu::next();
  check(!hasOrangeBorder(root), "profile focus uses fill, not orange borders");
  Menu::enter();
  check(contains(root, "Input mode"), "profile opens shared settings list");
  Menu::enter();
  Menu::next();
  Menu::setReportHz(4000);
  settle();
  Menu::back();
  check(Settings::value(1, 0) == 0,
        "profile refresh and cancel preserve original draft");
  Menu::back();
  Menu::back();
  Menu::back();
  check(Menu::screen().page == Menu::PageId::Menu,
        "nested Back returns through profile levels");
  Menu::next();
  settle();
  Menu::enter();
  check(Menu::screen().page == Menu::PageId::About, "open About");
  check(!hasNavigationHint(root), "About has no navigation footer");
  Menu::setPeer("Test board", "2.0");
  check(contains(root, "Test board"), "peer updates refresh About");
  Menu::back();
  Menu::next();
  settle();
  Menu::enter();
  check(Menu::screen().page == Menu::PageId::Monitor, "open Monitor");
  check(!hasNavigationHint(root), "Monitor has no navigation footer");
  Menu::back();

  Menu::setProfile(1, 1000, "Main");
  check(Profile::Data::nameCount() <= Profile::Data::kNamesMax,
        "profile count includes space for default and new cards");
  for (int i = 0; i < 3; ++i) {
    Menu::next();
    settle();
  }
  Menu::enter();
  Menu::enter();
  Menu::next();
  Menu::next();
  Menu::next();
  Menu::enter();
  Menu::setProfile(1, 1, "Main");
  settle();
  check(Menu::screen().page == Menu::PageId::Profiles &&
        !contains(root, "Input mode"),
        "profile list changes close stale editors and rebuild safely");
  Menu::back();
  Menu::setProfile(1, 2, "Main");
}

void selectHome(uint8_t item) {
  for (int i = 0; i < 5 && Menu::screen().item != item; ++i) {
    Menu::next();
    settle();
  }
  check(Menu::screen().page == Menu::PageId::Menu &&
        Menu::screen().item == item, "select home summary");
}

void homeSummaryChecks(lv_obj_t *root) {
  selectHome(0);
  Menu::setLink(false);
  check(contains(root, "Waiting") && !contains(root, "4000 Hz") &&
        !contains(root, "Test board") && !contains(root, "Main"),
        "disconnected summary hides stale board telemetry");
  Menu::setLink(true);
  check(contains(root, "Connected") && contains(root, "4000 Hz") &&
        contains(root, "Test board") && contains(root, "Main"),
        "connected summary refreshes reported state in place");
  Menu::setPeer("", "");
  Menu::setReportHz(0);
  check(!contains(root, "0 Hz") && contains(root, "--"),
        "missing peer identity and rate stay unknown");
  Menu::setPeer("Test board", "2.0");
  Menu::setReportHz(4000);

  selectHome(1);
  check(contains(root, "INPUT / LOCAL PREVIEW") &&
        contains(root, "Button") && contains(root, "60%") &&
        contains(root, "8000 Hz") && !contains(root, "4000 Hz"),
        "Options summary reads the shared draft, not the reported rate");
  Menu::enter();
  Menu::enter();
  Menu::next();
  Menu::enter();
  Menu::back();
  check(contains(root, "Gamepad"),
        "accepted option appears on returning to the home summary");
  Menu::enter();
  Menu::enter();
  Menu::prev();
  Menu::back();
  Menu::back();
  check(contains(root, "Gamepad"),
        "cancelled option does not change the home summary");
  lv_obj_update_layout(root);
  lv_obj_t *hero = findLabel(root, "Gamepad");
  check(hero && lv_obj_get_width(hero) == 215 &&
        lv_obj_get_style_text_font(hero, LV_PART_MAIN) ==
            &lv_font_montserrat_20,
        "headline has full column width and stronger typography");
  Settings::Editor editor;
  editor.open(root, 1, "Main", 0);
  editor.move(-1);
  editor.accept();
  Menu::refresh();

  selectHome(2);
  check(contains(root, "MAPPING / LOCAL PREVIEW") && contains(root, "Main") &&
        contains(root, "16") && contains(root, "2") &&
        contains(root, "Editable") && !contains(root, "hold"),
        "Mapping summarizes actual input capacity and remapped draft slots");
  Menu::setProfile(2, 2, "Second");
  check(contains(root, "Second") && contains(root, "0"),
        "Mapping summary follows the active profile's independent draft");
  Menu::setProfile(99, 100, "External");
  check(contains(root, "Unavailable") && contains(root, "--") &&
        !contains(root, "2"),
        "unsupported Mapping scope does not borrow another profile's changes");
  selectHome(1);
  check(contains(root, "--") && !contains(root, "Button") &&
        !contains(root, "60%"), "unsupported Options scope stays unavailable");
  Menu::setProfile(0, 2, "Ignored factory name");
  selectHome(2);
  check(contains(root, "Default") && contains(root, "Read-only") &&
        contains(root, "0"), "factory mapping has explicit read-only scope");

  Menu::setProfile(1, 2, "Main");
  selectHome(3);
  check(contains(root, "ACTIVE PROFILE") && contains(root, "PROFILE ID") &&
        contains(root, "USER TOTAL") && contains(root, "Main") &&
        !hasPositionFraction(root),
        "Profiles separates user count from default without an ID fraction");
  Menu::setProfile(1, 1000, "Main");
  check(contains(root, "1000"),
        "Profiles summary reports the model count without claiming a UI cap");
  Menu::setProfile(1, 2,
      "A very long profile name that needs truncation at the column edge");
  lv_obj_t *caption = findLabel(root, "ACTIVE PROFILE");
  hero = caption ? lv_obj_get_child(lv_obj_get_parent(caption), 1) : nullptr;
  lv_obj_update_layout(root);
  check(hero && lv_obj_get_style_text_font(hero, LV_PART_MAIN) ==
                    &lv_font_montserrat_14 &&
        lv_obj_get_width(hero) == 215 && lv_obj_get_height(hero) == 24 &&
        lv_label_get_long_mode(hero) == LV_LABEL_LONG_DOT,
        "long profile names use smaller type and a bounded one-line headline");
  Menu::setProfile(1, 2, "Main");

  selectHome(4);
  check(contains(root, "PANEL FIRMWARE") && contains(root, "MAIN FW") &&
        contains(root, "2.0") && contains(root, "CHIP") &&
        contains(root, "ESP32-S3") && contains(root, "DISPLAY") &&
        contains(root, "428 x 156") && !contains(root, "PROTOCOL"),
        "About labels describe firmware, chip and display accurately");
  Menu::setLink(false);
  check(!contains(root, "2.0") && contains(root, "--"),
        "disconnected About summary does not present cached main firmware");

  selectHome(0);
  Menu::next();
  Menu::next();
  Menu::setReportHz(2000);
  check(Menu::screen().item == 2 && contains(root, "MAPPING / LOCAL PREVIEW"),
        "rapid input and model refresh preserve the intended destination");
  settle();
  check(Menu::screen().item == 2 && contains(root, "MAPPING / LOCAL PREVIEW"),
        "both home springs settle on the latest summary");
  Menu::prev();
  Menu::prev();
  Menu::prev();
  Menu::next();
  check(Menu::screen().item == 0 && contains(root, "MAIN BOARD LINK"),
        "interrupted wraparound can reverse without losing input");
  Menu::next();
  Menu::enter();
  check(Menu::screen().page == Menu::PageId::Options,
        "enter during animation opens the intended item immediately");
  settle();
  check(lv_anim_count_running() == 0,
        "leaving home stops callbacks before their widgets are deleted");
  Menu::back();
  selectHome(0);
  check(!hasNavigationHint(root) && !hasOrangeBorder(root),
        "new home summaries retain hint-free, accent-only styling");
}

} // namespace

int main() {
  uint8_t *buffer = (uint8_t *)std::calloc(1, 428 * 156 * 2);
  if (!buffer) {
    return 1;
  }
  lv_init();
  lv_tick_set_cb(tick);
  lv_display_t *display = lv_display_create(428, 156);
  lv_display_set_flush_cb(display, flush);
  lv_display_set_buffers(display, buffer, nullptr, 428 * 156 * 2,
                         LV_DISPLAY_RENDER_MODE_FULL);
  lv_obj_t *root = lv_screen_active();
  columnChecks(root);
  indexedLabelChecks(root);
  selectorChecks(root);
  modalChecks(root);
  editorChecks(root);
  navigationChecks(root);
  homeSummaryChecks(root);
  lv_mem_monitor_t memory;
  lv_mem_monitor(&memory);
  check(memory.max_used < 64 * 1024, "UI fits the firmware LVGL heap budget");
  std::printf("ui: peak LVGL heap %zu bytes\n", memory.max_used);
  std::printf("ui: %d checks, %d failed\n", s_checks, s_failed);
  return s_failed ? 1 : 0;
}
