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

#include "ui/pages/pages.h"

#include <cstdio>

#include "ui/settings.h"
#include "ui/theme.h"
#include "ui/widgets/indexed_label.h"
#include "ui/widgets/selector.h"

namespace ThetaGP::Ui::Pages {

namespace {
Widgets::Selector s_selector;
Widgets::IndexedLabel s_source;
lv_obj_t *s_target;
lv_obj_t *s_position;
} // namespace

void drawMapping(lv_obj_t *parent, uint8_t selected) {
  const uint8_t count = Settings::inputCount();
  if (!count) {
    Theme::text(parent, "INPUT COUNT UNKNOWN", &lv_font_montserrat_14,
                Theme::TEXT, 8, 24, 388);
    Theme::text(parent, "Waiting for board configuration", &lv_font_montserrat_12,
                Theme::MUTED, 8, 52, 388);
    return;
  }
  char names[Settings::KEY_COUNT][16];
  const char *labels[Settings::KEY_COUNT];
  for (uint8_t i = 0; i < count; ++i) {
    Settings::formatButton(i, names[i], sizeof names[i]);
    labels[i] = names[i];
  }
  s_selector.build(parent, 0, 0, 186, 108, labels,
                    count, selected);
  lv_obj_t *detail = Theme::surface(parent, 200, 0, 204, 108);
  lv_obj_remove_flag(detail, LV_OBJ_FLAG_SCROLLABLE);
  s_source.build(detail, 12, 7, 124, 26);
  s_position = Theme::text(detail, "", &lv_font_montserrat_12,
                            Theme::MUTED, 141, 12, 50);
  lv_obj_set_style_text_align(s_position, LV_TEXT_ALIGN_RIGHT, 0);
  Theme::text(detail, "MAPPED TO", &lv_font_montserrat_12,
               Theme::MUTED, 12, 40, 176);
  s_target = Theme::text(detail, "", &lv_font_montserrat_20,
                          Theme::ACCENT, 12, 61, 176);
  refreshMapping(selected, false);
}

void refreshMapping(uint8_t selected, bool animate) {
  if (!s_source.isBuilt()) {
    return;
  }
  s_selector.select(selected, animate);
  char source[16];
  Settings::formatButton(selected, source, sizeof source);
  s_source.set(source);
  lv_label_set_text(s_target,
      Settings::keyName(Settings::mapping(Settings::activeProfile(), selected)));
  char position[16];
  std::snprintf(position, sizeof position, "%u/%u",
                (unsigned)selected + 1, (unsigned)Settings::inputCount());
  lv_label_set_text(s_position, position);
}

void dropMapping() {
  s_selector.drop();
  s_source.drop();
  s_target = s_position = nullptr;
}

} // namespace ThetaGP::Ui::Pages
