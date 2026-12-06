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

#include "ui/widgets/selector.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "ui/spring.h"
#include "ui/theme.h"

namespace ThetaGP::Ui::Widgets {

namespace {
constexpr int kPitch = 34;
constexpr int kThumb = 16;
} // namespace

void Selector::build(lv_obj_t *parent, int x, int y, int width, int height,
                     const char *const *labels, uint8_t count,
                     uint8_t selected) {
  drop();
  _count = labels ? std::min(count, CAPACITY) : 0;
  _height = height;
  _selected = _count ? std::min<uint8_t>(selected, _count - 1) : 0;
  _scroll = (float)_selected;

  lv_obj_t *window = lv_obj_create(parent);
  lv_obj_remove_style_all(window);
  lv_obj_set_pos(window, x, y);
  lv_obj_set_size(window, width, height);
  lv_obj_remove_flag(window, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *focus = Theme::surface(window, 0, (height - kPitch) / 2,
                                   width - 14, kPitch);
  Theme::fill(focus, Theme::SURFACE_HI);
  lv_obj_set_style_border_width(focus, 0, 0);
  lv_obj_remove_flag(focus, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *rail = Theme::surface(window, width - 4, 8, 2, height - 16);
  lv_obj_set_style_border_width(rail, 0, 0);
  lv_obj_remove_flag(rail, LV_OBJ_FLAG_SCROLLABLE);
  _thumb = Theme::surface(rail, 0, 0, 2, kThumb);
  Theme::fill(_thumb, Theme::ACCENT);
  lv_obj_set_style_border_width(_thumb, 0, 0);

  _list = lv_obj_create(window);
  lv_obj_remove_style_all(_list);
  lv_obj_set_size(_list, width - 14, std::max(1, (int)_count) * kPitch);
  lv_obj_remove_flag(_list, LV_OBJ_FLAG_SCROLLABLE);
  for (uint8_t i = 0; i < _count; ++i) {
    std::snprintf(_names[i], sizeof _names[i], "%s", labels[i]);
  }
  _first = -1;
  for (uint8_t i = 0; i < std::min(_count, VISIBLE); ++i) {
    _labels[i].build(_list, 8, i * kPitch + 5, width - 30, 24, true);
  }
  select(_selected, false);
}

void Selector::select(uint8_t selected, bool animate) {
  if (!_list || !_count) {
    return;
  }
  const uint8_t target = std::min<uint8_t>(selected, _count - 1);
  if (animate && target == _selected) {
    return;
  }
  _selected = target;
  layout();
  if (animate) {
    Spring::run(this, Spring::COLUMN, _scroll, (float)_selected, scrolled);
  } else {
    Spring::stop(this);
    _scroll = (float)_selected;
    layout();
  }
}

void Selector::scrolled(void *key, float value) {
  auto *selector = static_cast<Selector *>(key);
  selector->_scroll = value;
  selector->layout();
}

void Selector::layout() {
  if (!_list) {
    return;
  }
  const int first = std::clamp((int)std::floor(_scroll) - 2, 0,
                               std::max(0, (int)_count - VISIBLE));
  for (uint8_t i = 0; i < std::min(_count, VISIBLE); ++i) {
    const int at = first + i;
    if (_first != first) {
      _labels[i].set(_names[at]);
      lv_obj_set_y(lv_obj_get_child(_list, i), at * kPitch + 5);
    }
    const bool focused = at == _selected;
    _labels[i].style(focused, focused);
  }
  _first = first;
  lv_obj_set_y(_list, (int)std::lround((_height - kPitch) / 2.0f -
                                     _scroll * kPitch));
  const float progress = _count > 1
      ? std::clamp(_scroll / (_count - 1), 0.0f, 1.0f) : 0.0f;
  lv_obj_set_y(_thumb, (int)std::lround(progress * (_height - 16 - kThumb)));
}

void Selector::drop() {
  Spring::stop(this);
  _list = _thumb = nullptr;
  _count = 0;
  for (auto &label : _labels) {
    label.drop();
  }
}

} // namespace ThetaGP::Ui::Widgets
