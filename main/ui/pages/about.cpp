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

#include "build_info.h"
#include "ui/model.h"
#include "ui/theme.h"

namespace ThetaGP::Ui::Pages {

void drawAbout(lv_obj_t *parent, uint8_t selected) {
  (void)selected;
  Theme::text(parent, "ThetaGP", &lv_font_montserrat_20,
               Theme::TEXT, 4, 12, 160);
  Theme::text(parent, "COPROCESSOR", &lv_font_montserrat_12,
               Theme::ACCENT, 4, 40, 160);
  char firmware[40];
  std::snprintf(firmware, sizeof firmware, "%s / ESP32-S3",
                 BuildInfo::VERSION);
  Theme::text(parent, firmware, &lv_font_montserrat_12,
               Theme::MUTED, 4, 67, 160);

  const Model &m = model();
  const char *names[] = {"Main board", "Board FW", "Display", "Protocol"};
  const char *values[] = {m.peer_id[0] ? m.peer_id : "Not connected",
                          m.peer_version[0] ? m.peer_version : "--",
                          "NV3007 / 428x156", "ThetaGP.PB"};
  for (int i = 0; i < 4; ++i) {
    Theme::text(parent, names[i], &lv_font_montserrat_12,
                 Theme::MUTED, 170, 3 + i * 24, 88);
    lv_obj_t *value = Theme::text(parent, values[i], &lv_font_montserrat_12,
                                   Theme::TEXT, 258, 3 + i * 24, 146);
    lv_obj_set_style_text_align(value, LV_TEXT_ALIGN_RIGHT, 0);
  }
}

} // namespace ThetaGP::Ui::Pages
