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

inline constexpr uint8_t COUNT = 4;
inline constexpr uint8_t PROFILE_MAX = 4;
inline constexpr uint8_t KEY_COUNT = 16;

// Unsupported profile IDs stay unavailable instead of sharing another draft.
uint8_t activeProfile();
const char *name(uint8_t setting);
void format(uint8_t profile, uint8_t setting, char *out, size_t capacity);
int value(uint8_t profile, uint8_t setting);
const char *keyName(uint8_t key);
// Source slots use board input indices; target names are a separate domain.
void formatButton(uint8_t key, char *out, size_t capacity);
uint8_t mapping(uint8_t profile, uint8_t key);

// UI previews are scoped by profile and are never reported as board state.
class Editor {
public:
  void open(lv_obj_t *parent, uint8_t profile, const char *context,
            int setting = -1);
  void move(int step) {
    if (!_choosing || _profile != 0) {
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
