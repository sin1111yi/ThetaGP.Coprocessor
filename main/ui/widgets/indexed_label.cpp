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

#include "ui/widgets/indexed_label.h"

#include <algorithm>
#include <cstdio>

#include "ui/theme.h"

namespace ThetaGP::Ui::Widgets {

void IndexedLabel::build(lv_obj_t *parent, int x, int y, int width,
                         int height, bool centred, bool compact) {
  _width = width;
  _height = height;
  _centred = centred;
  _compact = compact;
  _root = lv_obj_create(parent);
  lv_obj_remove_style_all(_root);
  lv_obj_set_pos(_root, x, y);
  lv_obj_set_size(_root, width, height);
  lv_obj_remove_flag(_root, LV_OBJ_FLAG_SCROLLABLE);
  for (auto &part : _parts) {
    part = Theme::text(_root, "", &lv_font_montserrat_14,
                        Theme::TEXT, 0, 0, width);
  }
}

void IndexedLabel::set(const char *text) {
  if (!_root) {
    return;
  }
  text = text ? text : "";
  const char *number = text;
  while (*number && (*number < '0' || *number > '9')) {
    ++number;
  }
  const char *tail = number;
  while (*tail >= '0' && *tail <= '9') {
    ++tail;
  }
  char part[80];
  std::snprintf(part, sizeof part, "%.*s", (int)(number - text), text);
  lv_label_set_text(_parts[0], part);
  std::snprintf(part, sizeof part, "%.*s", (int)(tail - number), number);
  lv_label_set_text(_parts[1], part);
  lv_label_set_text(_parts[2], tail);
  style(_prominent, _focused, _enabled);
}

void IndexedLabel::style(bool prominent, bool focused, bool enabled) {
  _prominent = prominent;
  _focused = focused;
  _enabled = enabled;
  if (!_root) {
    return;
  }
  const bool indexed = lv_label_get_text(_parts[1])[0] != '\0';
  const lv_font_t *numberFont = _compact ? &lv_font_montserrat_12
      : prominent ? &lv_font_montserrat_20 : &lv_font_montserrat_14;
  const lv_font_t *wordFont = _compact ? &lv_font_montserrat_12 : indexed
      ? (prominent ? &lv_font_montserrat_14 : &lv_font_montserrat_12)
      : numberFont;
  const lv_font_t *fonts[] = {wordFont, numberFont, wordFont};
  int widths[3];
  int total = 0;
  for (int i = 0; i < 3; ++i) {
    lv_point_t size;
    lv_text_get_size(&size, lv_label_get_text(_parts[i]), fonts[i],
                      0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    widths[i] = size.x;
    total += size.x;
  }
  int x = _centred ? std::max(0, (_width - total) / 2) : 0;
  const int baseline = (_height - numberFont->line_height) / 2 +
                       numberFont->line_height - numberFont->base_line;
  for (int i = 0; i < 3; ++i) {
    lv_obj_set_style_text_font(_parts[i], fonts[i], 0);
    const uint32_t colour = !enabled ? Theme::MUTED
        : i == 1 && focused ? Theme::ACCENT
        : focused || i == 1 ? Theme::TEXT : Theme::MUTED;
    lv_obj_set_style_text_color(_parts[i], Theme::colour(colour), 0);
    lv_obj_set_pos(_parts[i], x,
        baseline - fonts[i]->line_height + fonts[i]->base_line);
    lv_obj_set_size(_parts[i], widths[i], fonts[i]->line_height);
    x += widths[i];
  }
}

void IndexedLabel::drop() {
  _root = nullptr;
  for (auto &part : _parts) {
    part = nullptr;
  }
}

} // namespace ThetaGP::Ui::Widgets
