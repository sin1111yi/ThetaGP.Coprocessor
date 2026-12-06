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

#pragma once

#include <cstddef>
#include <cstdint>

#include "ui/widgets/dialog.h"

namespace ThetaGP::Ui::Settings {

enum Setting : uint8_t {
  InputMode, Socd, FourWay, ReportRate, LogLevel, PressDebounce,
  ReleaseDebounce, LedMode, LedBrightness, LedHue, LedSaturation,
  LedRefresh, COUNT
};
enum class Group : uint8_t { Options, Lighting };
inline constexpr uint8_t OPTIONS_COUNT = LedMode;
inline constexpr uint8_t PROFILE_MAX = 15;
inline constexpr uint8_t KEY_COUNT = 32;
inline constexpr uint8_t TARGET_COUNT = 32;
inline constexpr uint8_t UNMAPPED = 255;

struct Field {
  const char *key;
  const char *label;
  int minimum;
  int maximum;
  int initial;
  int step;
  bool reboot = false;
};
const Field &field(uint8_t setting);
bool editable(uint8_t profile, uint8_t setting);
uint8_t inputCount();

// Unsupported profile IDs stay unavailable instead of sharing another draft.
uint8_t activeProfile();
const char *name(uint8_t setting);
void format(uint8_t profile, uint8_t setting, char *out, size_t capacity);
int value(uint8_t profile, uint8_t setting);
const char *keyName(uint8_t key);
// Source slots use board input indices; target names are a separate domain.
void formatButton(uint8_t key, char *out, size_t capacity);
uint8_t mapping(uint8_t profile, uint8_t key);
// A received table or a simulator fixture, in wire enum values. All slots,
// including unused padding, are copied before editing one input.
bool setMapping(uint8_t profile, const uint8_t *targets, size_t count);
// Simulator-only preview copy. Not a persisted profile body or wire encoder.
bool copyPreview(uint8_t source, uint8_t target);

// UI previews are scoped by profile and are never reported as board state.
class Editor {
public:
  void open(lv_obj_t *parent, uint8_t profile, const char *context,
            int setting = -1, Group group = Group::Options);
  void move(int step) {
    if (!_choosing || editable(_profile, _setting)) {
      _dialog.move(step);
    }
  }
  void accept();
  void back();
  void close() { _dialog.close(); }
  bool isOpen() const { return _dialog.isOpen(); }
  void foreground() { _dialog.foreground(); }

private:
  void list();
  void choices();
  Widgets::Dialog _dialog;
  uint8_t _profile = 0;
  uint8_t _setting = 0;
  bool _choosing = false;
  bool _returnList = false;
  Group _group = Group::Options;
  char _context[32] = {};
};

class MappingEditor {
public:
  void open(lv_obj_t *parent, uint8_t profile, int key = -1);
  void move(int step) { _dialog.move(step); }
  void accept();
  void back();
  void close() { _dialog.close(); }
  bool isOpen() const { return _dialog.isOpen(); }
  void foreground() { _dialog.foreground(); }

private:
  void list();
  void choices();
  Widgets::Dialog _dialog;
  uint8_t _profile = 0;
  uint8_t _key = 0;
  bool _choosing = false;
  bool _returnList = false;
};

} // namespace ThetaGP::Ui::Settings
