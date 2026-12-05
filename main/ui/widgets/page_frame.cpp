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

#include "ui/widgets/page_frame.h"

#include "ui/theme.h"
#include "ui/widgets/indexed_label.h"

namespace ThetaGP::Ui::Widgets {

lv_obj_t *pageFrame(lv_obj_t *root, const char *title,
                    const char *context) {
  Theme::text(root, title, &lv_font_montserrat_14, Theme::TEXT, 8, 0, 160);
  lv_obj_t *detail = Theme::text(root, context, &lv_font_montserrat_12,
                                 Theme::MUTED, 174, 2, 238);
  lv_obj_set_style_text_align(detail, LV_TEXT_ALIGN_RIGHT, 0);
  lv_obj_t *rule = lv_obj_create(root);
  lv_obj_remove_style_all(rule);
  lv_obj_set_pos(rule, 8, 21);
  lv_obj_set_size(rule, 404, 1);
  Theme::fill(rule, Theme::BORDER);

  lv_obj_t *body = lv_obj_create(root);
  lv_obj_remove_style_all(body);
  lv_obj_set_pos(body, 8, 26);
  lv_obj_set_size(body, 404, 108);
  lv_obj_remove_flag(body, LV_OBJ_FLAG_SCROLLABLE);

  return body;
}

void settingRow(lv_obj_t *parent, int y, int width, const char *label,
                const char *value, bool focused, bool enabled, bool indexed,
                int height, bool compact) {
  lv_obj_t *row = Theme::surface(parent, 0, y, width, height);
  lv_obj_set_style_radius(row, 5, 0);
  lv_obj_set_style_border_width(row, 0, 0);
  lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);
  if (focused) {
    Theme::fill(row, Theme::SURFACE_HI);
    lv_obj_t *mark = lv_obj_create(row);
    lv_obj_remove_style_all(mark);
    lv_obj_set_pos(mark, 0, 4);
    lv_obj_set_size(mark, 2, height - 8);
    Theme::fill(mark, Theme::ACCENT);
  } else {
    lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
  }
  // Reserve separate regions: long names never run beneath a value.
  const int valueWidth = width > 300 ? 140 : 94;
  if (indexed) {
    IndexedLabel name;
    name.build(row, 9, 0, width - valueWidth - 22, height, false, compact);
    name.set(label);
    name.style(false, focused, enabled);
  } else {
    lv_obj_t *name = Theme::text(row, label,
        compact ? &lv_font_montserrat_12 : &lv_font_montserrat_14,
        enabled ? Theme::TEXT : Theme::MUTED, 9, 0, width - valueWidth - 22);
    lv_obj_align(name, LV_ALIGN_LEFT_MID, 9, 0);
  }
  lv_obj_t *right = Theme::text(row, value, &lv_font_montserrat_12,
                                focused && enabled ? Theme::ACCENT
                                                   : Theme::MUTED,
                                width - valueWidth - 9, 0,
                                valueWidth);
  lv_obj_set_style_text_align(right, LV_TEXT_ALIGN_RIGHT, 0);
  lv_obj_align(right, LV_ALIGN_RIGHT_MID, -9, 0);
}

} // namespace ThetaGP::Ui::Widgets
