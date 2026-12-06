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

#include "ui/model.h"
#include "ui/theme.h"

namespace ThetaGP::Ui::Pages {

void drawMonitor(lv_obj_t *parent, uint8_t selected) {
  (void)selected;
  const Model &m = model();
  lv_obj_t *profile = Theme::surface(parent, 0, 0, 194, 96);
  Theme::text(profile, "ACTIVE PROFILE", &lv_font_montserrat_12,
               Theme::MUTED, 12, 9, 170);
  Theme::text(profile, m.profile_name, &lv_font_montserrat_20,
               Theme::TEXT, 12, 30, 170);
  char position[32];
  std::snprintf(position, sizeof position, "ID %u / %u stored",
                 (unsigned)m.profile_id, (unsigned)m.profile_count);
  Theme::text(profile, position, &lv_font_montserrat_12,
               Theme::MUTED, 12, 71, 170);

  lv_obj_t *link = Theme::surface(parent, 202, 0, 202, 96);
  Theme::text(link, "CONNECTION", &lv_font_montserrat_12,
               Theme::MUTED, 12, 9, 118);
  Theme::text(link, m.link ? "Connected" : "Waiting", &lv_font_montserrat_14,
               m.link ? Theme::ACCENT : Theme::MUTED, 12, 31, 178);
  char rate[32];
  if (m.link) {
    std::snprintf(rate, sizeof rate, "%u Hz", (unsigned)m.report_hz);
  } else {
    std::snprintf(rate, sizeof rate, "-- Hz");
  }
  Theme::text(link, rate, &lv_font_montserrat_20,
               Theme::TEXT, 12, 58, 178);
}

} // namespace ThetaGP::Ui::Pages
