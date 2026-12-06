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

#include "ui/widgets/dialog.h"

#include <algorithm>
#include <cstdio>

#include "ui/theme.h"
#include "ui/widgets/page_frame.h"

namespace ThetaGP::Ui::Widgets {

namespace {
// 80% of the original 380x140 window, always centred in its parent.
constexpr int kWindowWidth = 304;
constexpr int kWindowHeight = 112;
constexpr int kBodyWidth = 286;
constexpr int kBodyHeight = 84;
constexpr int kVisibleRows = 4;
constexpr int kRowPitch = kBodyHeight / kVisibleRows;
constexpr int kListWidth = 276;
constexpr int kTrackX = 282;
constexpr int kTrackY = 4;
constexpr int kTrackHeight = 76;
constexpr int kThumbHeight = 12;
} // namespace

void Dialog::open(lv_obj_t *parent) {
  if (isOpen()) {
    return;
  }
  _overlay = lv_obj_create(parent);
  lv_obj_remove_style_all(_overlay);
  lv_obj_set_size(_overlay, lv_obj_get_width(parent), lv_obj_get_height(parent));
  lv_obj_remove_flag(_overlay, LV_OBJ_FLAG_SCROLLABLE);
  Theme::fill(_overlay, Theme::BG);
  lv_obj_set_style_bg_opa(_overlay, LV_OPA_70, 0);

  _window = Theme::surface(_overlay,
      (lv_obj_get_width(parent) - kWindowWidth) / 2,
      (lv_obj_get_height(parent) - kWindowHeight) / 2,
      kWindowWidth, kWindowHeight);
  lv_obj_remove_flag(_window, LV_OBJ_FLAG_SCROLLABLE);
  _title.build(_window, 9, 2, 160, 21, false, true);
  _context = Theme::text(_window, "", &lv_font_montserrat_12,
                         Theme::MUTED, 171, 6, 121);
  lv_obj_set_style_text_align(_context, LV_TEXT_ALIGN_RIGHT, 0);
  _body = lv_obj_create(_window);
  lv_obj_remove_style_all(_body);
  lv_obj_set_pos(_body, 8, 24);
  lv_obj_set_size(_body, kBodyWidth, kBodyHeight);
  lv_obj_remove_flag(_body, LV_OBJ_FLAG_SCROLLABLE);
}

void Dialog::show(const DialogSpec &spec) {
  if (!isOpen()) {
    return;
  }
  _kind = spec.kind;
  _count = spec.rows ? std::min(spec.count, CAPACITY) : 0;
  _selected = _count ? std::min<uint8_t>(spec.selected, _count - 1) : 0;
  _minimum = spec.minimum;
  _maximum = std::max(spec.minimum, spec.maximum);
  _value = std::clamp(spec.value, _minimum, _maximum);
  _step = std::max(1, spec.step);
  std::snprintf(_unit, sizeof _unit, "%s", spec.unit ? spec.unit : "");
  std::snprintf(_message, sizeof _message, "%s",
                spec.message ? spec.message : "");
  _title.set(spec.title);
  lv_label_set_text(_context, spec.context ? spec.context : "");
  for (uint8_t i = 0; i < _count; ++i) {
    const DialogRow &source = spec.rows[i];
    _rows[i].id = source.id;
    std::snprintf(_rows[i].label, sizeof _rows[i].label, "%s",
                  source.label ? source.label : "");
    std::snprintf(_rows[i].value, sizeof _rows[i].value, "%s",
                  source.value ? source.value : "");
    _rows[i].checked = source.checked;
    _rows[i].enabled = source.enabled;
    _rows[i].indexed = source.indexed;
  }
  paint();
  foreground();
}

void Dialog::paint() {
  lv_obj_clean(_body);
  if (_kind == DialogKind::Message) {
    Theme::text(_body, _message, &lv_font_montserrat_12,
                Theme::TEXT, 7, 10, kBodyWidth - 14);
    return;
  }
  if (_kind == DialogKind::Number) {
    char number[32];
    std::snprintf(number, sizeof number, "%d%s", _value, _unit);
    lv_obj_t *label = Theme::text(_body, number, &lv_font_montserrat_14,
                                  Theme::ACCENT, 0, 16, kBodyWidth);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    constexpr int kRangeWidth = 240;
    lv_obj_t *range = Theme::surface(_body,
        (kBodyWidth - kRangeWidth) / 2, 53, kRangeWidth, 3);
    lv_obj_set_style_border_width(range, 0, 0);
    if (_maximum > _minimum && _value > _minimum) {
      lv_obj_t *amount = Theme::surface(range, 0, 0,
          kRangeWidth * (_value - _minimum) / (_maximum - _minimum), 3);
      Theme::fill(amount, Theme::ACCENT);
      lv_obj_set_style_border_width(amount, 0, 0);
    }
    return;
  }
  if (_kind == DialogKind::Confirm) {
    Theme::text(_body, _message, &lv_font_montserrat_12,
                Theme::TEXT, 7, 6, kBodyWidth - 14);
    constexpr int gap = 8;
    constexpr int width = (kBodyWidth - gap) / 2;
    const char *labels[] = {"CANCEL", "CONFIRM"};
    for (uint8_t i = 0; i < 2; ++i) {
      const bool focused = _selected == i;
      lv_obj_t *button = Theme::surface(_body, i * (width + gap), 52,
                                        width, 24);
      lv_obj_set_style_radius(button, 5, 0);
      lv_obj_set_style_border_width(button, 0, 0);
      lv_obj_remove_flag(button, LV_OBJ_FLAG_SCROLLABLE);
      Theme::fill(button, focused ? Theme::SURFACE_HI : Theme::SURFACE);
      if (focused) {
        lv_obj_t *mark = Theme::surface(button, 0, 5, 2, 14);
        lv_obj_set_style_border_width(mark, 0, 0);
        Theme::fill(mark, Theme::ACCENT);
      }
      lv_obj_t *label = Theme::text(button, labels[i], &lv_font_montserrat_12,
          focused ? Theme::TEXT : Theme::MUTED, 0, 0, width);
      lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
      lv_obj_align(label, LV_ALIGN_CENTER, 0, 0);
    }
    return;
  }
  const int top = std::max(0, (int)_selected - kVisibleRows + 1);
  for (int i = 0; i < kVisibleRows && top + i < _count; ++i) {
    const Row &row = _rows[top + i];
    settingRow(_body, i * kRowPitch, kListWidth, row.label,
                row.checked ? LV_SYMBOL_OK : row.value,
                top + i == _selected, row.enabled, row.indexed,
                kRowPitch - 2, true);
  }
  if (_count > 1) {
    // The thumb follows the cursor, including on lists that fit in view.
    // No position fraction competes with the actual setting values.
    lv_obj_t *track = Theme::surface(_body, kTrackX, kTrackY,
                                     2, kTrackHeight);
    Theme::fill(track, Theme::BORDER);
    lv_obj_set_style_border_width(track, 0, 0);
    lv_obj_remove_flag(track, LV_OBJ_FLAG_SCROLLABLE);
    const int offset = (kTrackHeight - kThumbHeight) * _selected / (_count - 1);
    lv_obj_t *thumb = Theme::surface(track, 0, offset, 2, kThumbHeight);
    Theme::fill(thumb, Theme::ACCENT);
    lv_obj_set_style_border_width(thumb, 0, 0);
    lv_obj_remove_flag(thumb, LV_OBJ_FLAG_SCROLLABLE);
  }
}

void Dialog::move(int step) {
  if (!isOpen() || !step) {
    return;
  }
  if (_kind == DialogKind::Number) {
    _value = std::clamp(_value + step * _step, _minimum, _maximum);
  } else if (_kind == DialogKind::Confirm) {
    _selected = step > 0 ? 1 : 0;
  } else if (_count) {
    _selected = (uint8_t)std::clamp<int>(_selected + step, 0, _count - 1);
  }
  paint();
}

bool Dialog::canAccept() const {
  return isOpen() && (_kind != DialogKind::List ||
                      (_count && _rows[_selected].enabled));
}

uint16_t Dialog::selectedId() const {
  return _count ? _rows[_selected].id : 0;
}

void Dialog::foreground() {
  if (isOpen()) {
    lv_obj_move_foreground(_overlay);
  }
}

void Dialog::close() {
  if (isOpen()) {
    lv_obj_delete(_overlay);
  }
  _title.drop();
  _overlay = _window = _body = _context = nullptr;
}

} // namespace ThetaGP::Ui::Widgets
