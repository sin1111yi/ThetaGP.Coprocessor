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

#include "ui/settings.h"

#include <algorithm>
#include <cstdio>

#include "ui/model.h"

namespace ThetaGP::Ui::Settings {

namespace {

const char *const kNames[COUNT] = {
    "Input mode", "Brightness", "SOCD", "Report rate"};
const char *const kModes[] = {"Button", "Gamepad"};
const char *const kSocd[] = {"Off", "Up priority", "Down priority"};
const int kRates[] = {1000, 2000, 4000, 8000};
const char *const kKeys[KEY_COUNT] = {
    "B1", "B2", "B3", "B4", "L1", "R1", "L2", "R2",
    "S1", "S2", "L3", "R3", "A1", "A2", "UP", "DN"};

struct Draft {
  bool initialized = false;
  int values[COUNT] = {0, 50, 0, 8000};
  uint8_t targets[KEY_COUNT] = {};
};

Draft s_drafts[PROFILE_MAX + 1];

Draft &draft(uint8_t profile) {
  Draft &item = s_drafts[profile <= PROFILE_MAX ? profile : 0];
  if (!item.initialized) {
    item.initialized = true;
    if (profile == model().profile_id) {
      item.values[3] = (int)model().report_hz;
    }
    for (uint8_t i = 0; i < KEY_COUNT; ++i) {
      item.targets[i] = i;
    }
  }
  return item;
}

void formatValue(uint8_t setting, int selected, char *out, size_t capacity) {
  switch (setting) {
  case 0:
    std::snprintf(out, capacity, "%s", kModes[std::clamp(selected, 0, 1)]);
    break;
  case 1:
    std::snprintf(out, capacity, "%d%%", selected);
    break;
  case 2:
    std::snprintf(out, capacity, "%s", kSocd[std::clamp(selected, 0, 2)]);
    break;
  default:
    std::snprintf(out, capacity, "%d Hz", selected);
    break;
  }
}

} // namespace

uint8_t activeProfile() {
  return model().profile_id <= PROFILE_MAX
      ? (uint8_t)model().profile_id : UINT8_MAX;
}

const char *name(uint8_t setting) {
  return setting < COUNT ? kNames[setting] : "";
}

int value(uint8_t profile, uint8_t setting) {
  return setting < COUNT ? draft(profile).values[setting] : 0;
}

void format(uint8_t profile, uint8_t setting, char *out, size_t capacity) {
  if (profile > PROFILE_MAX) {
    std::snprintf(out, capacity, "%s", "--");
    return;
  }
  formatValue(setting, value(profile, setting), out, capacity);
}

const char *keyName(uint8_t key) {
  return key < KEY_COUNT ? kKeys[key] : "--";
}

void formatButton(uint8_t key, char *out, size_t capacity) {
  if (key < KEY_COUNT) {
    std::snprintf(out, capacity, "BTN%u", (unsigned)key);
  } else {
    std::snprintf(out, capacity, "%s", "--");
  }
}

uint8_t mapping(uint8_t profile, uint8_t key) {
  return profile <= PROFILE_MAX && key < KEY_COUNT
      ? draft(profile).targets[key] : KEY_COUNT;
}

void Editor::open(lv_obj_t *parent, uint8_t profile, const char *context,
                  int setting) {
  _profile = profile <= PROFILE_MAX ? profile : 0;
  _setting = setting >= 0 && setting < COUNT ? (uint8_t)setting : 0;
  _returnList = setting < 0;
  std::snprintf(_context, sizeof _context, "%s", context ? context : "");
  _dialog.open(parent);
  if (_returnList) {
    list();
  } else {
    choices();
  }
}

void Editor::list() {
  _choosing = false;
  Widgets::DialogRow rows[COUNT];
  char values[COUNT][24];
  for (uint8_t i = 0; i < COUNT; ++i) {
    format(_profile, i, values[i], sizeof values[i]);
    rows[i] = {i, name(i), values[i], false, _profile != 0};
  }
  Widgets::DialogSpec spec{"Options", _profile ? _context : "Read-only",
                           rows, COUNT, _setting};
  _dialog.show(spec);
}

void Editor::choices() {
  _choosing = true;
  Widgets::DialogSpec spec{name(_setting), _profile ? _context : "Read-only"};
  const int current = value(_profile, _setting);
  if (_setting == 1) {
    spec.kind = Widgets::DialogKind::Number;
    spec.value = current;
    spec.unit = "%";
    _dialog.show(spec);
    return;
  }
  Widgets::DialogRow rows[4];
  char labels[4][24];
  spec.count = _setting == 0 ? 2 : (_setting == 2 ? 3 : 4);
  for (uint8_t i = 0; i < spec.count; ++i) {
    const int candidate = _setting == 3 ? kRates[i] : i;
    formatValue(_setting, candidate, labels[i], sizeof labels[i]);
    rows[i] = {(uint16_t)candidate, labels[i], "",
               candidate == current, _profile != 0};
    if (candidate == current) {
      spec.selected = i;
    }
  }
  spec.rows = rows;
  _dialog.show(spec);
}

void Editor::accept() {
  if (!_dialog.canAccept() || !_profile) {
    return;
  }
  if (!_choosing) {
    _setting = (uint8_t)_dialog.selectedId();
    choices();
    return;
  }
  draft(_profile).values[_setting] =
      _setting == 1 ? _dialog.value() : _dialog.selectedId();
  if (_returnList) {
    list();
  } else {
    close();
  }
}

void Editor::back() {
  if (_choosing && _returnList) {
    list();
  } else {
    close();
  }
}

void MappingEditor::open(lv_obj_t *parent, uint8_t profile, int key) {
  _profile = profile <= PROFILE_MAX ? profile : 0;
  _key = key >= 0 && key < KEY_COUNT ? (uint8_t)key : 0;
  _returnList = key < 0;
  _dialog.open(parent);
  if (_returnList) {
    list();
  } else {
    choices();
  }
}

void MappingEditor::list() {
  _choosing = false;
  Widgets::DialogRow rows[KEY_COUNT];
  char labels[KEY_COUNT][16];
  for (uint8_t i = 0; i < KEY_COUNT; ++i) {
    formatButton(i, labels[i], sizeof labels[i]);
    rows[i] = {i, labels[i], keyName(mapping(_profile, i)),
               false, _profile != 0, true};
  }
  Widgets::DialogSpec spec{"Mapping", _profile ? "Preview" : "Read-only",
                           rows, KEY_COUNT, _key};
  _dialog.show(spec);
}

void MappingEditor::choices() {
  _choosing = true;
  Widgets::DialogRow rows[KEY_COUNT];
  const uint8_t current = mapping(_profile, _key);
  for (uint8_t i = 0; i < KEY_COUNT; ++i) {
    rows[i] = {i, keyName(i), "", i == current, _profile != 0};
  }
  char title[32];
  char button[16];
  formatButton(_key, button, sizeof button);
  std::snprintf(title, sizeof title, "%s / Target", button);
  Widgets::DialogSpec spec{title, _profile ? "Preview" : "Read-only",
                           rows, KEY_COUNT, current};
  _dialog.show(spec);
}

void MappingEditor::accept() {
  if (!_dialog.canAccept() || !_profile) {
    return;
  }
  if (!_choosing) {
    _key = (uint8_t)_dialog.selectedId();
    choices();
    return;
  }
  draft(_profile).targets[_key] = (uint8_t)_dialog.selectedId();
  if (_returnList) {
    list();
  } else {
    close();
  }
}

void MappingEditor::back() {
  if (_choosing && _returnList) {
    list();
  } else {
    close();
  }
}

} // namespace ThetaGP::Ui::Settings
