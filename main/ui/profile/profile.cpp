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

#include "ui/profile/profile.h"

#include "ui/profile/profile_data.h"
#include "ui/profile/profile_actions.h"
#include "ui/profile/profile_menu.h"
#include "ui/profile/profile_names.h"
#include "ui/profile/profile_popup.h"
#include "ui/theme.h"

namespace ThetaGP::Ui::Profile {

namespace {

constexpr int kRightRows = Data::kRows;

enum Focus : uint8_t { kNames, kMenu, kSettings };

Focus s_focus;

// Which card the mark sits on.
int s_name;
uint8_t s_nameCount;
uint8_t s_ids[Data::kNamesMax];

// The right column: which line the mark is on, and how far the four-line
// window has travelled into the five.
int s_row;
int s_offset;
bool s_fromNames;

lv_obj_t *s_root;

// ── the right column ──

// The top line of the menu the column shows: where the mark has scrolled it,
// and no further than the line a window is open on.
int rightTop(void) {
  int top = s_offset;
  if (top > Data::kMenuRows - kRightRows) {
    top = Data::kMenuRows - kRightRows;
  }
  return top;
}

// Which of those lines the mark is on; -1 while it is on the names.
int rightMark(void) {
  switch (s_focus) {
  case kMenu:
    return s_row - rightTop();
  case kSettings:
    // The window is open on this line; the list it holds marks itself.
    return s_row - rightTop();
  default:
    return -1;
  }
}

// Puts the column at rest on the window the offset names.
void rightShow(void) {
  Menu::show((uint8_t)s_name, rightTop(), rightMark());
}

// Slides the column one card, in the direction the mark moved.
void rightScroll(int step) {
  Menu::slide((uint8_t)s_name, rightTop(), rightMark(), step);
}

// ── the window ──

// Opens the window on the settings of the profile the menu is showing.
void openPopup(void) {
  if (Popup::isOpen()) {
    return;
  }
  char name[26];
  Data::nameLabel((uint8_t)s_name, name, sizeof name);
  Popup::open(lv_screen_active(), Data::profileId((uint8_t)s_name), name,
              s_row == Data::Mapping,
              s_row == Data::Lighting ? Settings::Group::Lighting
                                      : Settings::Group::Options);
  s_focus = Popup::isOpen() ? kSettings : kMenu;
  rightShow();
}

// ── the level ──

} // namespace

void build(lv_obj_t *root) {
  s_root = root;
  s_nameCount = Data::nameCount();
  for (uint8_t i = 0; i < s_nameCount; ++i) {
    s_ids[i] = Data::profileId(i);
  }
  if (s_name >= s_nameCount) {
    s_name = 0;
  }
  s_offset = 0;

  Names::build(root, s_nameCount, s_name);
  Menu::build(root);
  Theme::text(root, "Profiles", &lv_font_montserrat_14,
               Theme::TEXT, 8, 0, 160);
  if (!Data::listComplete()) {
    Theme::text(root, "Active only", &lv_font_montserrat_12,
                 Theme::MUTED, 300, 2, 112);
  } else {
    Theme::text(root, Actions::context(), &lv_font_montserrat_12,
                 Theme::MUTED, 300, 2, 112);
  }

  // A page rebuilt under an open window opens it again: the mark keeps the
  // state it was left in.
  if (s_focus == kSettings) {
    openPopup();
  }
  rightShow();
}

void free(void) {
  Names::stop();
  Popup::close();
  Menu::drop();
  Names::drop();
  s_root = nullptr;
}

void layout(void) {
  bool changed = s_nameCount != Data::nameCount();
  for (uint8_t i = 0; !changed && i < s_nameCount; ++i) {
    changed = s_ids[i] != Data::profileId(i);
  }
  if (changed) {
    const bool action = Popup::isAction();
    uint8_t selected = s_ids[s_name];
    if (action && Actions::status().state == Actions::State::Succeeded &&
        Actions::status().request.kind == Actions::Kind::Create) {
      selected = Actions::status().created;
    }
    if (!action) {
      Popup::close();
      s_focus = kNames;
    }
    lv_obj_t *root = s_root;
    Names::stop();
    Names::drop();
    Menu::drop();
    s_name = 0;
    for (uint8_t i = 0; i < Data::nameCount(); ++i) {
      if (Data::profileId(i) == selected) s_name = i;
    }
    lv_obj_clean(root);
    build(root);
  }
  Names::layout();
  rightShow();
  Popup::foreground();
}

void move(int step) {
  switch (s_focus) {
  case kNames: {
    const int target = s_name + step;
    if (target < 0 || target >= s_nameCount) {
      return;
    }
    s_name = target;
    Names::slide((uint8_t)s_name);
    rightShow();
    break;
  }
  case kMenu: {
    int row = s_row + step;
    if (row < 0) {
      row = 0;
    }
    if (row >= Data::kMenuRows) {
      row = Data::kMenuRows - 1;
    }
    const int was = s_offset;
    s_row = row;
    // The four-line window follows the mark once it would leave it.
    if (s_row < s_offset) {
      s_offset = s_row;
    }
    if (s_row >= s_offset + kRightRows) {
      s_offset = s_row - kRightRows + 1;
    }
    if (s_offset != was) {
      rightScroll(step);
    } else {
      rightShow();
    }
    break;
  }
  case kSettings: {
    Popup::move(step);
    break;
  }
  }
}

void enter(void) {
  switch (s_focus) {
  case kNames:
    s_fromNames = Data::isNew((uint8_t)s_name);
    if (s_fromNames) {
      Popup::create(lv_screen_active());
      s_focus = kSettings;
      rightShow();
      break;
    }
    // The focus leaves the names for the profile's own menu.
    s_focus = kMenu;
    s_row = 0;
    s_offset = 0;
    rightShow();
    break;
  case kMenu:
    s_fromNames = false;
    if (s_row == Data::Activate && !Data::isActive((uint8_t)s_name)) {
      char name[32];
      Data::nameLabel((uint8_t)s_name, name, sizeof name);
      Popup::activate(lv_screen_active(), Data::profileId((uint8_t)s_name), name);
      if (Popup::isOpen()) s_focus = kSettings;
      rightShow();
    } else if (s_row == Data::Options || s_row == Data::Mapping ||
               s_row == Data::Lighting) {
      openPopup();
    }
    break;
  case kSettings:
    Popup::enter();
    if (!Popup::isOpen()) {
      s_focus = s_fromNames ? kNames : kMenu;
      rightShow();
    }
    break;
  }
}

bool leave(void) {
  switch (s_focus) {
  case kSettings:
    Popup::back();
    if (Popup::isOpen()) {
      return true;
    }
    s_focus = s_fromNames ? kNames : kMenu;
    s_offset = 0;
    if (s_row >= kRightRows) {
      s_offset = s_row - kRightRows + 1;
    }
    rightShow();
    return true;
  case kMenu:
    s_focus = kNames;
    s_offset = 0;
    rightShow();
    return true;
  default:
    return false;
  }
}

uint8_t item(void) { return (uint8_t)(s_focus == kNames ? s_name : s_row); }

} // namespace ThetaGP::Ui::Profile
