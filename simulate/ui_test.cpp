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
#include <initializer_list>

#include "lvgl.h"
#include "ui/menu.h"
#include "ui/model.h"
#include "ui/profile/profile_data.h"
#include "ui/profile/profile_actions.h"
#include "ui/profile/profile_popup.h"
#include "profile_simulator.h"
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
  char names[32][16];
  const char *labels[32];
  for (int i = 0; i < 32; ++i) {
    std::snprintf(names[i], sizeof names[i], "BTN%d", i);
    labels[i] = names[i];
  }
  selector.build(root, 0, 0, 186, 108, labels, 32, 16);
  viewport = lv_obj_get_child(root, -1);
  list = lv_obj_get_child(viewport, -1);
  lv_obj_update_layout(root);
  check(lv_obj_get_child_count(list) == 5 && contains(viewport, "BTN16") &&
        !contains(viewport, "BTN0"),
        "32-input selector recycles five rows around the selected input");
  selector.select(31, true);
  s_now += 30;
  lv_timer_handler();
  selector.select(12, true);
  settle();
  check(contains(viewport, "BTN12") && lv_obj_get_y(list) == 37 - 12 * 34,
        "interrupted virtual scrolling centres the latest input");
  selector.select(31, false);
  lv_obj_update_layout(root);
  check(contains(viewport, "BTN31") && !contains(viewport, "BTN12"),
        "recycled selector labels update at the last input");
  selector.drop();
  lv_obj_clean(root);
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
  check(contains(root, "R3"), "long list scrolls to final item");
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
  check(contains(root, "CANCEL") && contains(root, "CONFIRM"),
        "confirmation displays both choices together");
  lv_obj_t *cancel = findLabel(root, "CANCEL");
  lv_obj_t *confirm = findLabel(root, "CONFIRM");
  check(cancel && confirm &&
        lv_obj_get_y(lv_obj_get_parent(cancel)) ==
            lv_obj_get_y(lv_obj_get_parent(confirm)) &&
        lv_obj_get_x(lv_obj_get_parent(cancel)) <
            lv_obj_get_x(lv_obj_get_parent(confirm)),
        "confirmation choices are side by side with Cancel on the left");
  dialog.move(1);
  check(dialog.selected() == 1, "confirmation can select accept");
  check(contains(root, "CANCEL") && contains(root, "CONFIRM"),
        "both confirmation choices stay visible after moving focus");
  confirm = findLabel(root, "CONFIRM");
  check(confirm && lv_color_eq(
            lv_obj_get_style_bg_color(lv_obj_get_parent(confirm), LV_PART_MAIN),
            Theme::colour(Theme::SURFACE_HI)),
        "selected confirmation uses surface fill without an outline");
  dialog.move(-1);
  check(dialog.selected() == 0 && contains(root, "CONFIRM"),
        "reverse navigation returns to Cancel without hiding Confirm");
  check(labelsUseFont(overlay, &lv_font_montserrat_12) &&
        !hasOrangeBorder(root) && !hasNavigationHint(root),
        "confirmation retains compact type, accent-only focus and no footer hint");
  dialog.close();
  check(!dialog.isOpen(), "modal closes cleanly");
}

void selectHome(uint8_t item) {
  for (int i = 0; i < 5 && Menu::screen().item != item; ++i) {
    Menu::next();
    settle();
  }
  check(Menu::screen().page == Menu::PageId::Menu &&
        Menu::screen().item == item, "select home summary");
}

void seedMenu() {
  Menu::init();
  Menu::setInputCount(16);
  const Model::ProfileEntry entries[] = {
      {0, "Default"}, {1, "Main"}, {7, "Arcade"}};
  Menu::setProfileList(entries, 3);
  uint8_t targets[Settings::KEY_COUNT];
  for (uint8_t i = 0; i < Settings::KEY_COUNT; ++i) {
    targets[i] = i;
  }
  for (uint8_t profile : {uint8_t(0), uint8_t(1), uint8_t(7)}) {
    Settings::setMapping(profile, targets, sizeof targets);
  }
  for (int i = 0; i < 6; ++i) {
    settle();
  }
}

void editorChecks(lv_obj_t *root) {
  check(std::strcmp(Settings::field(Settings::InputMode).key,
                    "usb.input_mode") == 0 &&
        Settings::field(Settings::InputMode).reboot,
        "USB mode retains its protocol key and reboot requirement");
  check(!Settings::field(Settings::ReportRate).key[0] &&
        !Settings::editable(1, Settings::ReportRate),
        "board report rate is telemetry, not an invented setting");
  check(Settings::field(Settings::LedBrightness).maximum == 128 &&
        Settings::field(Settings::LedSaturation).maximum == 255 &&
        Settings::field(Settings::LedHue).maximum == 360,
        "lighting fields keep raw protocol ranges");
  check(Settings::PROFILE_MAX == 15 && Settings::KEY_COUNT == 32,
        "profile ID and remap capacity match the board");
  check(std::strcmp(Settings::keyName(0), "UP") == 0 &&
        std::strcmp(Settings::keyName(4), "B1") == 0 &&
        std::strcmp(Settings::keyName(31), "E8") == 0 &&
        std::strcmp(Settings::keyName(255), "Unmapped") == 0,
        "mapping uses GamepadButton wire values including Unmapped");

  Settings::Editor editor;
  editor.open(root, 1, "Main", Settings::InputMode);
  check(contains(root, "Generic HID") && contains(root, "Restart / draft"),
        "USB editor names actual modes and reboot semantics");
  editor.move(-4); // 14 -> 3, including the disabled keyboard entry.
  editor.accept();
  check(editor.isOpen() && Settings::value(1, Settings::InputMode) == 14,
        "unsupported keyboard mode cannot be committed");
  editor.move(1);
  editor.back();
  check(Settings::value(1, Settings::InputMode) == 14,
        "USB mode cancel preserves its sparse enum value");
  editor.open(root, 1, "Main", Settings::InputMode);
  editor.move(-3); // 14 -> 4.
  editor.accept();
  check(Settings::value(1, Settings::InputMode) == 4 &&
        Settings::value(7, Settings::InputMode) == 14,
        "USB mode saves protocol value 4 for PS4, scoped by profile");

  editor.open(root, 1, "Main", Settings::Socd);
  editor.move(-3);
  editor.accept();
  check(Settings::value(1, Settings::Socd) == 1,
        "Neutral uses SOCD value 1 rather than an old preview index");
  editor.open(root, 1, "Main", Settings::Socd);
  editor.move(1);
  editor.back();
  check(Settings::value(1, Settings::Socd) == 1,
        "cancelled SOCD choice does not change its draft");

  editor.open(root, 1, "Main", Settings::LedBrightness);
  check(contains(root, "128"), "LED brightness starts at raw maximum 128");
  editor.move(-1);
  editor.back();
  check(Settings::value(1, Settings::LedBrightness) == 128,
        "numeric cancellation leaves LED brightness unchanged");
  editor.open(root, 1, "Main", Settings::LedBrightness);
  editor.move(-1);
  editor.accept();
  char formatted[40];
  Settings::format(1, Settings::LedBrightness, formatted, sizeof formatted);
  check(Settings::value(1, Settings::LedBrightness) == 127 &&
        std::strcmp(formatted, "127 (99%)") == 0,
        "brightness retains the raw value and only derives the percentage");
  editor.open(root, 0, "Default", Settings::LedBrightness);
  editor.move(-1000);
  editor.accept();
  check(Settings::value(0, Settings::LedBrightness) == 128 &&
        contains(root, "Read-only"), "factory lighting is read-only");
  editor.close();
  editor.open(root, 99, "Unknown", Settings::LedBrightness);
  editor.move(-100);
  editor.accept();
  editor.close();
  check(Settings::value(0, Settings::LedBrightness) == 128,
        "invalid profile never aliases the factory draft");
  editor.open(root, 1, "Main", -1, Settings::Group::Lighting);
  check(contains(root, "RGB STRIP") && contains(root, "LED EFFECT") &&
        !contains(root, "SOCD MODE"), "lighting is a separate settings group");
  editor.move(4);
  editor.accept();
  check(contains(root, "LED REFRESH"), "fifth lighting field is reachable");
  editor.back();
  editor.back();

  Settings::MappingEditor mapping;
  mapping.open(root, 1, 0);
  mapping.move(31);
  mapping.accept();
  check(Settings::mapping(1, 0) == 31,
        "mapping chooses a target beyond the physical input count");
  mapping.open(root, 1, 0);
  mapping.move(1);
  mapping.accept();
  check(Settings::mapping(1, 0) == 255, "Unmapped commits wire sentinel 255");
  mapping.open(root, 1, 15);
  mapping.move(-11); // R3 (15) -> B1 (4).
  mapping.back();
  check(Settings::mapping(1, 15) == 15, "mapping cancel retains the target");
  mapping.open(root, 1, 15);
  mapping.move(-11);
  mapping.accept();
  check(Settings::mapping(1, 15) == 4 &&
        Settings::mapping(1, 31) == 31 &&
        Settings::mapping(7, 15) == 15,
        "editing one input preserves table padding and other profiles");
  mapping.open(root, 0, 0);
  mapping.move(1);
  mapping.accept();
  check(Settings::mapping(0, 0) == 0, "factory mapping cannot be changed");
  mapping.close();
  mapping.open(root, 1);
  mapping.move(15);
  check(contains(root, "BTN15") &&
        labelsUseFont(lv_obj_get_child(root, -1), &lv_font_montserrat_12),
        "profile mapping scrolls physical inputs in compact type");
  mapping.back();
  uint8_t invalid[Settings::KEY_COUNT] = {};
  invalid[31] = 254;
  check(!Settings::setMapping(1, invalid, sizeof invalid) &&
        Settings::mapping(1, 31) == 31,
        "invalid table is rejected atomically");
  mapping.open(root, 1, 15);
  mapping.move(1);
  Menu::setInputCount(4);
  mapping.accept();
  check(!mapping.isOpen() && Settings::mapping(1, 15) == 4,
        "a removed physical input cannot commit a stale target dialog");
  mapping.open(root, 1);
  mapping.move(3);
  Menu::setInputCount(1);
  mapping.accept();
  check(mapping.isOpen() && !contains(lv_obj_get_child(root, -1), "BTN3"),
        "stale mapping list selection reloads the remaining inputs");
  mapping.close();
  Menu::setInputCount(16);
}

void navigationChecks(lv_obj_t *root) {
  selectHome(1);
  Menu::enter();
  check(contains(root, "USB INPUT MODE") && contains(root, "SOCD MODE") &&
        contains(root, "FOUR-WAY MODE") && contains(root, "REPORT RATE"),
        "Options starts with real USB and direction settings plus telemetry");
  check(!contains(root, "LED BRIGHTNESS") && !hasNavigationHint(root),
        "Options does not mix strip brightness or navigation hints");
  Menu::next();
  Menu::next();
  Menu::next();
  const uint32_t children = lv_obj_get_child_count(root);
  Menu::enter();
  check(lv_obj_get_child_count(root) == children,
        "report-rate row does not open an editor");
  for (int i = 0; i < 3; ++i) Menu::next();
  check(contains(root, "RELEASE DEBOUNCE"),
        "Options scrolls to system settings without adding a new page");
  Menu::back();

  selectHome(2);
  Menu::enter();
  check(Menu::screen().page == Menu::PageId::Mapping &&
        contains(root, "BTN0") && contains(root, "Unmapped"),
        "Mapping separates source BTN0 from its Unmapped destination");
  for (int i = 0; i < 20; ++i) Menu::next();
  settle();
  check(Menu::screen().item == 15 && contains(root, "B1"),
        "Mapping clamps to physical inputs, showing protocol target B1");
  Menu::setInputCount(4);
  check(Menu::screen().item == 3 && !contains(root, "BTN15"),
        "reduced input count clamps selection before drawing");
  Menu::setInputCount(0);
  Menu::enter();
  check(contains(root, "INPUT COUNT UNKNOWN"),
        "unknown hardware input count is not fabricated");
  Menu::setInputCount(32);
  for (int i = 0; i < 40; ++i) Menu::next();
  settle();
  check(Menu::screen().item == 31 && contains(root, "BTN31"),
        "selector supports all 32 physical inputs");
  Menu::enter();
  check(contains(root, "BTN31 / Target"),
        "32-input selector and full target dialog fit together");
  Menu::back();
  Menu::back();
  Menu::setInputCount(16);

  selectHome(3);
  Menu::enter();
  check(Profile::Data::nameCount() == 4 &&
        Profile::Data::profileId(2) == 7 &&
        Profile::Data::isNew(3),
        "Profiles uses supplied sparse IDs and a separate New entry");
  Menu::next();
  settle();
  Menu::enter();
  check(contains(root, "NAME") && contains(root, "STATE") &&
        contains(root, LV_SYMBOL_RIGHT), "profile rows retain uppercase labels");
  Menu::setInputCount(0);
  Menu::next();
  Menu::next();
  Menu::next();
  Menu::enter(); // Mapping is unavailable until the physical count is known.
  Menu::next();
  Menu::next();
  Menu::enter();
  check(contains(root, "RGB STRIP") && contains(root, "LED EFFECT"),
        "unavailable Mapping does not trap focus before profile RGB STRIP");
  Menu::setInputCount(16);
  Menu::back();
  Menu::back();
  Menu::back();
  check(Menu::screen().page == Menu::PageId::Menu,
        "Back unwinds lighting, profile menu and profile level");

  selectHome(3);
  Menu::enter();
  Menu::next();
  settle();
  Menu::enter();
  for (int i = 0; i < Profile::Data::Options; ++i) Menu::next();
  Menu::enter();
  const Model::ProfileEntry replaced[] = {
      {0, "Default"}, {7, "Arcade"}, {12, "Travel"}};
  Menu::setProfileList(replaced, 3);
  check(!contains(root, "USB INPUT MODE"),
        "same-size profile list with new IDs closes stale editors");
  Menu::setProfileList(nullptr, 0);
  check(Profile::Data::nameCount() == 2 &&
        Profile::Data::profileId(0) == model().profile_id &&
        contains(root, "Active only"),
        "without a list, only the known active profile is displayed");
  Menu::back();

  selectHome(4);
  Menu::enter();
  Menu::setPeer("Test board", "2.0");
  check(contains(root, "Test board"), "About refreshes board identity");
  Menu::back();
  selectHome(0);
  Menu::enter();
  check(!hasNavigationHint(root), "Monitor has no navigation footer");
  Menu::back();
}

void homeSummaryChecks(lv_obj_t *root) {
  selectHome(0);
  Menu::setReportHz(4000);
  Menu::setLink(false);
  check(contains(root, "Waiting") && !contains(root, "4000 Hz"),
        "disconnected summary hides stale telemetry");
  Menu::setLink(true);
  check(contains(root, "Connected") && contains(root, "4000 Hz"),
        "connected summary updates telemetry");
  selectHome(1);
  check(contains(root, "PS4") && contains(root, "Neutral") &&
        contains(root, "4000 Hz") && !contains(root, "8000 Hz"),
        "Options summary combines accurate draft enums and read-only rate");
  selectHome(2);
  check(contains(root, "ASSIGNED") && contains(root, "15"),
        "mapping summary counts assigned targets, not identity differences");
  Menu::setInputCount(0);
  check(contains(root, "--"), "unknown input count remains unknown in summary");
  Menu::setInputCount(16);
  Menu::setProfile(15, 16, "Last profile");
  check(contains(root, "Last profile") && contains(root, "Editable"),
        "profile ID 15 is supported, not confused with its list position");
  Menu::setProfile(99, 16, "Unknown");
  check(contains(root, "Unavailable"), "invalid profile is not editable");
  Menu::setProfile(0, 16, "Default");
  check(contains(root, "Read-only"), "factory profile is shown read-only");
  Menu::setProfile(1, 16, "Main");
  selectHome(3);
  check(contains(root, "STORED") && contains(root, "16") &&
        !contains(root, "USER TOTAL"),
        "profile count is labeled as stored total, including factory");
  char reused[80] = "Renamed profile";
  Menu::setProfile(1, 16, reused);
  reused[0] = 'X';
  check(contains(root, "Renamed profile"),
        "model owns profile names independently of receive buffers");
  Menu::setProfile(1, 16, reused);
  check(contains(root, "Xenamed profile"), "same-ID rename refreshes the screen");
  Menu::setProfile(1, 16,
      "A very long profile name that must fit into one bounded headline");
  lv_obj_t *caption = findLabel(root, "ACTIVE PROFILE");
  lv_obj_t *hero = caption
      ? lv_obj_get_child(lv_obj_get_parent(caption), 1) : nullptr;
  lv_obj_update_layout(root);
  check(hero && lv_obj_get_style_text_font(hero, LV_PART_MAIN) ==
                    &lv_font_montserrat_14 &&
        lv_label_get_long_mode(hero) == LV_LABEL_LONG_DOT,
        "long profile names retain compact, bounded typography");
  Menu::setProfile(1, 3, "Main");
  selectHome(4);
  check(contains(root, "PANEL FIRMWARE") && contains(root, "MAIN FW"),
        "About distinguishes the panel and main board firmware");
  selectHome(0);
  Menu::next();
  Menu::next();
  Menu::setReportHz(2000);
  settle();
  check(Menu::screen().item == 2 && contains(root, "MAPPING / LOCAL PREVIEW"),
        "rapid input and model updates settle on the intended summary");
  Menu::prev();
  Menu::enter();
  check(Menu::screen().page == Menu::PageId::Options,
        "enter during animation opens the intended item");
  settle();
  check(lv_anim_count_running() == 0, "leaving home stops both springs");
  Menu::back();
  check(!hasNavigationHint(root) && !hasOrangeBorder(root),
        "corrected menus preserve hint-free and accent-only presentation");
}

void profileActionChecks(lv_obj_t *root) {
  namespace Actions = Profile::Actions;
  const Model::ProfileEntry original[] = {
      {0, "Default"}, {1, "Main"}, {7, "Arcade"}};
  Actions::configure(Actions::Backend::Simulator);
  check(Menu::setProfiles(original, 3, 1), "atomic profile snapshot accepted");
  const Model::ProfileEntry partial[] = {{1, "Main"}, {7, "Arcade"}};
  check(!Menu::setProfiles(partial, 2, 1) && model().listed_profiles == 3,
        "a full acknowledged list must include the factory profile");
  selectHome(3);
  Menu::enter();
  for (int i = 0; i < 20; ++i) Menu::prev();
  Menu::next();
  Menu::next(); // No settle: Enter must use the final target, not the animation.
  Menu::enter();
  Menu::next();
  Menu::next();
  Menu::enter();
  check(contains(root, "Activate Arcade?") && contains(root, "CANCEL") &&
        contains(root, "CONFIRM"),
        "rapid profile navigation activates the intended sparse ID with cancel default");
  Menu::enter(); // Default Cancel.
  Actions::Request request;
  check(!Actions::take(request) && model().profile_id == 1,
        "default activation cancel emits no request and changes no active marker");
  Menu::enter();
  Menu::next();
  Menu::enter();
  check(contains(root, "Please wait") && model().profile_id == 1,
        "confirmed activation waits for acknowledgement without optimistic state");
  check(Actions::take(request) && request.kind == Actions::Kind::Activate &&
        request.profile == 7 && !Actions::take(request),
        "activation request carries the actual ID and is consumed once");
  check(!Actions::activate(0), "second mutation is refused while one is pending");
  const uint32_t activation = request.token;
  check(!Actions::complete(activation + 1, original, 3, 7) &&
        model().profile_id == 1, "unrelated reply cannot switch the active profile");
  check(Actions::complete(activation, original, 3, 7) &&
        model().profile_id == 7 && contains(root, "Profile active"),
        "matching activation reply updates the marker and result window");
  check(!Actions::complete(activation, original, 3, 1),
        "duplicate reply cannot roll the active profile back");
  Menu::enter();
  check(!Profile::Popup::isOpen() && contains(root, "ACTIVE"),
        "acknowledged active profile has a non-actionable ACTIVE row");
  Menu::enter();
  check(!Profile::Popup::isOpen(), "ACTIVE does not submit redundant activation");
  Menu::back(); // Menu -> names.
  Menu::next(); // New, after Arcade.
  Menu::enter();
  check(contains(root, "COPY FROM") && contains(root, "Default"),
        "New entry opens a source-profile selector, including factory");
  Menu::next(); // Main source.
  Menu::enter();
  check(contains(root, "Create Profile 1 from Main?") && contains(root, "CANCEL") &&
        contains(root, "CONFIRM"),
        "creation confirmation names the source and automatic display name");
  Menu::back();
  check(contains(root, "COPY FROM") && !Actions::take(request),
        "Back before creation submission returns to sources without a mutation");
  Menu::enter();
  Menu::next();
  Menu::enter();
  check(model().listed_profiles == 3 && Actions::take(request) &&
        request.kind == Actions::Kind::Create && request.profile == 1,
        "creating a copy leaves the list unchanged until the reply");
  const Model::ProfileEntry created[] = {
      {0, "Default"}, {1, "Main"}, {7, "Arcade"}, {12, "Profile 1"}};
  check(Actions::complete(request.token, created, 4, 7, 12) &&
        model().profile_id == 7 && model().profile_count == 4 &&
        contains(root, "Profile created"),
        "creation uses the returned ID, preserves active selection and keeps result visible");
  Menu::enter();
  check(Menu::screen().item == 3 && !Profile::Popup::isOpen(),
        "closing creation result focuses the newly created profile, not New");
  Menu::enter(); // Created profile menu.
  Menu::next();
  Menu::next();
  Menu::enter();
  Menu::next();
  Menu::enter();
  check(Actions::take(request), "created profile can be submitted for activation");
  Actions::fail(request.token, Actions::Error::Rejected);
  check(contains(root, "Operation failed") && model().profile_id == 7,
        "refused activation reports failure without changing the active profile");
  Menu::back();
  Menu::back();
  Menu::back(); // Home.

  check(Actions::activate(0) && Actions::take(request),
        "factory is a valid activation target despite read-only settings");
  check(Actions::complete(request.token, created, 4, 0),
        "factory activation can be acknowledged");
  check(Actions::activate(1) && Actions::take(request), "timeout request queued");
  const uint32_t expired = request.token;
  for (int i = 0; i < 6; ++i) settle();
  check(Actions::status().state == Actions::State::Failed &&
        Actions::status().error == Actions::Error::Timeout &&
        model().profile_id == 0 && !Actions::complete(expired, created, 4, 1),
        "timeout and late reply never produce false success");
  check(!Actions::create(1, "Retry") &&
        Actions::status().error == Actions::Error::RefreshRequired,
        "uncertain outcome blocks blind retries until a fresh list arrives");
  Menu::setProfiles(created, 4, 0);

  Actions::configure(Actions::Backend::Coprocessor);
  Menu::setLink(true);
  check(Actions::activate(1) && Actions::take(request),
        "Coprocessor adapter can consume the same UI intent");
  Menu::setLink(false);
  Actions::tick();
  check(Actions::status().error == Actions::Error::Disconnected &&
        model().profile_id == 0, "disconnect fails a pending operation safely");
  Actions::configure(Actions::Backend::Unavailable);
  Profile::Popup::create(root);
  check(contains(root, "Profile commands are not connected yet.") &&
        !Actions::take(request), "unwired firmware cannot report simulated success");
  Profile::Popup::close();

  Actions::configure(Actions::Backend::Simulator);
  Menu::setProfileList(nullptr, 0);
  Profile::Popup::create(root);
  check(contains(root, "Waiting for the complete profile list."),
        "creation waits for a real list instead of inferring IDs from count");
  Profile::Popup::close();
  Model::ProfileEntry full[16];
  for (uint8_t i = 0; i < 16; ++i) {
    full[i].id = i;
    std::snprintf(full[i].name, sizeof full[i].name, "Stored %u", (unsigned)i);
  }
  Menu::setProfiles(full, 16, 1);
  selectHome(3);
  Menu::enter();
  for (int i = 0; i < 20; ++i) Menu::next();
  Menu::enter();
  check(contains(root, "All 15 user profile slots are occupied.") &&
        model().profile_count == 16,
        "full profile store has a clear New refusal, without phantom entries");
  Menu::back();
  Menu::back();

  Menu::setProfiles(original, 3, 1);
  check(Actions::activate(7) && Actions::take(request), "invalid reply test queued");
  const Model::ProfileEntry duplicate[] = {{0, "Default"}, {7, "A"}, {7, "B"}};
  check(!Actions::complete(request.token, duplicate, 3, 7) &&
        model().profile_id == 1 && model().listed_profiles == 3,
        "malformed list is rejected without partially publishing the snapshot");
  Menu::setProfiles(original, 3, 1);
  check(Actions::create(1, "Copy") && Actions::take(request),
        "create with valid source is queued");
  check(!Actions::complete(request.token, original, 3, 1, 1) &&
        model().listed_profiles == 3, "creation cannot overwrite an existing ID");

  Menu::setProfiles(original, 3, 1);
  ThetaGP::Simulate::Profiles::init();
  check(Actions::create(1, "Simulation copy"), "simulator copy queued");
  ThetaGP::Simulate::Profiles::tick();
  check(model().listed_profiles == 3, "simulator backend also waits before acknowledging");
  for (int i = 0; i < 30; ++i) {
    s_now += 10;
    lv_timer_handler();
    ThetaGP::Simulate::Profiles::tick();
  }
  check(model().listed_profiles == 4 && model().profiles[2].id == 2 &&
        model().profile_id == 1 &&
        Settings::value(2, Settings::InputMode) == Settings::value(1, Settings::InputMode) &&
        Settings::mapping(2, 0) == Settings::mapping(1, 0),
        "delayed simulator acknowledgement creates a copy without activating it");
  check(!hasOrangeBorder(root) && !hasNavigationHint(root),
        "profile action flow preserves accent-only, hint-free styling");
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
  seedMenu();
  editorChecks(root);
  navigationChecks(root);
  homeSummaryChecks(root);
  profileActionChecks(root);
  lv_mem_monitor_t memory;
  lv_mem_monitor(&memory);
  check(memory.max_used < 64 * 1024, "UI fits the firmware LVGL heap budget");
  std::printf("ui: peak LVGL heap %zu bytes\n", memory.max_used);
  std::printf("ui: %d checks, %d failed\n", s_checks, s_failed);
  return s_failed ? 1 : 0;
}
