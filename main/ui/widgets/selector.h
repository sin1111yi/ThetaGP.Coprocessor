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

#include <cstdint>

#include "lvgl.h"
#include "ui/widgets/indexed_label.h"

namespace ThetaGP::Ui::Widgets {

// A bounded, centred vertical selector. LVGL copies the supplied labels;
// callers own selection and call drop() before cleaning the parent.
class Selector {
public:
  static constexpr uint8_t CAPACITY = 32;

  void build(lv_obj_t *parent, int x, int y, int width, int height,
             const char *const *labels, uint8_t count, uint8_t selected);
  void select(uint8_t selected, bool animate);
  void drop();

private:
  static constexpr uint8_t VISIBLE = 5;
  static void scrolled(void *key, float value);
  void layout();
  lv_obj_t *_list = nullptr;
  lv_obj_t *_thumb = nullptr;
  IndexedLabel _labels[VISIBLE];
  char _names[CAPACITY][32] = {};
  int _first = -1;
  uint8_t _count = 0;
  uint8_t _selected = 0;
  int _height = 0;
  float _scroll = 0;
};

} // namespace ThetaGP::Ui::Widgets
