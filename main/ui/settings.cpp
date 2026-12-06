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
#include <cstring>

#include "ui/model.h"

namespace ThetaGP::Ui::Settings {

namespace {

constexpr Field kFields[COUNT] = {
    {"usb.input_mode", "USB INPUT MODE", 0, 255, 14, 1, true},
    {"map.socd", "SOCD MODE", 0, 4, 4, 1},
    {"map.four_way", "FOUR-WAY MODE", 0, 1, 0, 1},
    {"", "REPORT RATE", 0, 0, 0, 1},
    {"sys.log", "LOG LEVEL", 0, 2, 0, 1},
    {"sys.deb_samp", "PRESS DEBOUNCE", 2, 32, 2, 1},
    {"sys.deb_thr", "RELEASE DEBOUNCE", 32, 34, 32, 1},
    {"led.mode", "LED EFFECT", 0, 2, 1, 1},
    {"led.bri", "LED BRIGHTNESS", 0, 128, 128, 1},
    {"led.hue", "LED HUE", 0, 360, 180, 1},
    {"led.sat", "LED SATURATION", 0, 255, 255, 1},
    {"led.rgb.hz", "LED REFRESH", 1, 100, 10, 1},
};

struct Choice { uint16_t value; const char *label; bool enabled = true; };
// Values are InputMode's wire numbers. Modes answered by the HID fallback
// name that fallback; Keyboard is not offered by the toolkit or this menu.
constexpr Choice kModes[] = {
    {0, "XInput"}, {1, "Switch (HID)"}, {2, "PS3 (HID)"},
    {3, "Keyboard (unsupported)", false}, {4, "PS4"}, {5, "Xbox One"},
    {13, "PS5 (HID)"}, {14, "Generic HID"}, {15, "Switch Pro (HID)"},
    {255, "Config (no USB)"}};
constexpr Choice kSocd[] = {
    {0, "Up priority"}, {1, "Neutral"}, {2, "Last input"},
    {3, "First input"}, {4, "Bypass"}};
constexpr Choice kBoolean[] = {{0, "Off"}, {1, "On"}};
constexpr Choice kLog[] = {{0, "Info"}, {1, "Warning"}, {2, "Error"}};
constexpr Choice kLed[] = {{0, "Off"}, {1, "Rainbow"}, {2, "Solid"}};
constexpr const char *kTargets[TARGET_COUNT] = {
    "UP", "DOWN", "LEFT", "RIGHT", "B1", "B2", "B3", "B4",
    "L1", "R1", "L2", "R2", "S1", "S2", "L3", "R3",
    "A1", "A2", "A3", "A4", "DU", "DD", "DL", "DR",
    "E1", "E2", "E3", "E4", "E5", "E6", "E7", "E8"};

struct Choices { const Choice *rows; uint8_t count; };
Choices choicesFor(uint8_t setting) {
  switch (setting) {
  case InputMode: return {kModes, 10};
  case Socd: return {kSocd, 5};
  case FourWay: return {kBoolean, 2};
  case LogLevel: return {kLog, 3};
  case LedMode: return {kLed, 3};
  default: return {nullptr, 0};
  }
}

struct Draft {
  bool initialized = false;
  int values[COUNT] = {};
  uint8_t targets[KEY_COUNT] = {};
};
Draft s_drafts[PROFILE_MAX + 1];

Draft &draft(uint8_t profile) {
  Draft &item = s_drafts[profile];
  if (!item.initialized) {
    item.initialized = true;
    for (uint8_t i = 0; i < COUNT; ++i) {
      item.values[i] = kFields[i].initial;
    }
    std::fill_n(item.targets, KEY_COUNT, UNMAPPED);
  }
  return item;
}

void formatValue(uint8_t setting, int number, char *out, size_t capacity) {
  const Choices choices = choicesFor(setting);
  for (uint8_t i = 0; i < choices.count; ++i) {
    if (choices.rows[i].value == number) {
      std::snprintf(out, capacity, "%s", choices.rows[i].label);
      return;
    }
  }
  switch (setting) {
  case LedBrightness:
    std::snprintf(out, capacity, "%d (%d%%)", number, number * 100 / 128);
    break;
  case LedHue: std::snprintf(out, capacity, "%d deg", number); break;
  case LedRefresh: std::snprintf(out, capacity, "%d Hz", number); break;
  case PressDebounce:
  case ReleaseDebounce:
    std::snprintf(out, capacity, "%d scans", number);
    break;
  default: std::snprintf(out, capacity, "%d", number); break;
  }
}

} // namespace

const Field &field(uint8_t setting) {
  return kFields[setting < COUNT ? setting : ReportRate];
}

bool editable(uint8_t profile, uint8_t setting) {
  return profile > 0 && profile <= PROFILE_MAX && setting < COUNT &&
         field(setting).key[0];
}

uint8_t inputCount() { return model().input_count; }

uint8_t activeProfile() {
  return model().profile_id <= PROFILE_MAX
      ? (uint8_t)model().profile_id : UINT8_MAX;
}

const char *name(uint8_t setting) {
  return setting < COUNT ? field(setting).label : "";
}

int value(uint8_t profile, uint8_t setting) {
  if (setting == ReportRate) {
    return (int)model().report_hz;
  }
  return profile <= PROFILE_MAX && setting < COUNT
      ? draft(profile).values[setting] : 0;
}

void format(uint8_t profile, uint8_t setting, char *out, size_t capacity) {
  if (setting == ReportRate) {
    if (model().link && model().report_hz) {
      std::snprintf(out, capacity, "%u Hz", (unsigned)model().report_hz);
    } else {
      std::snprintf(out, capacity, "--");
    }
  } else if (profile > PROFILE_MAX || setting >= COUNT) {
    std::snprintf(out, capacity, "--");
  } else {
    formatValue(setting, value(profile, setting), out, capacity);
  }
}

const char *keyName(uint8_t target) {
  return target == UNMAPPED ? "Unmapped"
      : target < TARGET_COUNT ? kTargets[target] : "--";
}

void formatButton(uint8_t key, char *out, size_t capacity) {
  if (key < inputCount()) {
    std::snprintf(out, capacity, "BTN%u", (unsigned)key);
  } else {
    std::snprintf(out, capacity, "--");
  }
}

uint8_t mapping(uint8_t profile, uint8_t key) {
  return profile <= PROFILE_MAX && key < KEY_COUNT
      ? draft(profile).targets[key] : UNMAPPED;
}

bool setMapping(uint8_t profile, const uint8_t *targets, size_t count) {
  if (profile > PROFILE_MAX || !targets || count != KEY_COUNT) {
    return false;
  }
  for (size_t i = 0; i < count; ++i) {
    if (targets[i] >= TARGET_COUNT && targets[i] != UNMAPPED) {
      return false;
    }
  }
  std::copy_n(targets, KEY_COUNT, draft(profile).targets);
  return true;
}

bool copyPreview(uint8_t source, uint8_t target) {
  if (source > PROFILE_MAX || !target || target > PROFILE_MAX || source == target) {
    return false;
  }
  draft(target) = draft(source);
  return true;
}

void Editor::open(lv_obj_t *parent, uint8_t profile, const char *context,
                  int setting, Group group) {
  _profile = profile;
  _group = group;
  _setting = setting >= 0 && setting < COUNT ? (uint8_t)setting
      : group == Group::Lighting ? LedMode : InputMode;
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
  const uint8_t first = _group == Group::Lighting ? LedMode : InputMode;
  const uint8_t end = _group == Group::Lighting ? COUNT : OPTIONS_COUNT;
  Widgets::DialogRow rows[COUNT];
  char values[COUNT][32];
  for (uint8_t i = first; i < end; ++i) {
    format(_profile, i, values[i], sizeof values[i]);
    rows[i - first] = {i, name(i), values[i], false, i != ReportRate};
  }
  Widgets::DialogSpec spec{
      _group == Group::Lighting ? "RGB STRIP" : "Options",
      _profile > PROFILE_MAX ? "Unavailable"
          : _profile ? "Local draft" : "Read-only",
      rows, (uint8_t)(end - first), (uint8_t)(_setting - first)};
  _dialog.show(spec);
}

void Editor::choices() {
  _choosing = true;
  const bool enabled = editable(_profile, _setting);
  Widgets::DialogSpec spec{name(_setting), !enabled ? "Read-only"
      : field(_setting).reboot ? "Restart / draft" : "Local draft"};
  const int current = value(_profile, _setting);
  const Choices choices = choicesFor(_setting);
  if (!choices.count) {
    spec.kind = Widgets::DialogKind::Number;
    spec.value = current;
    spec.minimum = field(_setting).minimum;
    spec.maximum = field(_setting).maximum;
    spec.step = field(_setting).step;
    spec.unit = _setting == LedHue ? " deg"
        : _setting == LedRefresh || _setting == ReportRate ? " Hz"
        : _setting == PressDebounce || _setting == ReleaseDebounce
          ? " scans" : "";
    if (!enabled) {
      spec.minimum = spec.maximum = current;
    }
    _dialog.show(spec);
    return;
  }
  Widgets::DialogRow rows[10];
  spec.count = choices.count;
  for (uint8_t i = 0; i < choices.count; ++i) {
    const Choice &candidate = choices.rows[i];
    rows[i] = {candidate.value, candidate.label, "",
               candidate.value == current, enabled && candidate.enabled};
    if (candidate.value == current) {
      spec.selected = i;
    }
  }
  spec.rows = rows;
  _dialog.show(spec);
}

void Editor::accept() {
  if (!_dialog.canAccept()) {
    return;
  }
  if (!_choosing) {
    _setting = (uint8_t)_dialog.selectedId();
    choices();
    return;
  }
  if (!editable(_profile, _setting)) {
    return;
  }
  draft(_profile).values[_setting] = choicesFor(_setting).count
      ? _dialog.selectedId() : _dialog.value();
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
  if (!inputCount()) {
    return;
  }
  _profile = profile;
  _key = key >= 0 && key < inputCount() ? (uint8_t)key : 0;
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
  for (uint8_t i = 0; i < inputCount(); ++i) {
    formatButton(i, labels[i], sizeof labels[i]);
    rows[i] = {i, labels[i], keyName(mapping(_profile, i)), false, true, true};
  }
  Widgets::DialogSpec spec{"Mapping", _profile > PROFILE_MAX ? "Unavailable"
                           : _profile ? "Local draft" : "Read-only",
                           rows, inputCount(), _key};
  _dialog.show(spec);
}

void MappingEditor::choices() {
  _choosing = true;
  Widgets::DialogRow rows[TARGET_COUNT + 1];
  const uint8_t current = mapping(_profile, _key);
  const bool enabled = _profile > 0 && _profile <= PROFILE_MAX;
  for (uint8_t i = 0; i <= TARGET_COUNT; ++i) {
    const uint8_t target = i == TARGET_COUNT ? UNMAPPED : i;
    rows[i] = {target, keyName(target), "", target == current, enabled};
  }
  char title[32];
  char button[16];
  formatButton(_key, button, sizeof button);
  std::snprintf(title, sizeof title, "%s / Target", button);
  Widgets::DialogSpec spec{title, enabled ? "Local draft" : "Read-only",
                           rows, TARGET_COUNT + 1,
                           current == UNMAPPED ? TARGET_COUNT : current};
  _dialog.show(spec);
}

void MappingEditor::accept() {
  if (!_dialog.canAccept()) {
    return;
  }
  if (!inputCount() || (_choosing && _key >= inputCount())) {
    close();
    return;
  }
  if (!_choosing) {
    _key = (uint8_t)_dialog.selectedId();
    if (_key >= inputCount()) {
      list();
      return;
    }
    choices();
    return;
  }
  if (!_profile || _profile > PROFILE_MAX) {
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
