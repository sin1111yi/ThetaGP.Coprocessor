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

#include "lvgl.h"

namespace ThetaGP::Ui::Widgets {

// Text with its first numeric run distinguished by size and colour. Parts
// share a baseline without inserting spaces; LVGL owns the copied strings.
class IndexedLabel {
public:
  void build(lv_obj_t *parent, int x, int y, int width, int height,
             bool centred = false, bool compact = false);
  void set(const char *text);
  void style(bool prominent, bool focused = true, bool enabled = true);
  bool isBuilt() const { return _root != nullptr; }
  void drop();

private:
  lv_obj_t *_root = nullptr;
  lv_obj_t *_parts[3] = {};
  int _width = 0;
  int _height = 0;
  bool _centred = false;
  bool _compact = false;
  bool _prominent = false;
  bool _focused = true;
  bool _enabled = true;
};

} // namespace ThetaGP::Ui::Widgets
