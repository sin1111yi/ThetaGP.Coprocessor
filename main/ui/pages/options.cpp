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

#include "ui/model.h"
#include "ui/settings.h"
#include "ui/widgets/page_frame.h"

namespace ThetaGP::Ui::Pages {

void drawOptions(lv_obj_t *parent, uint8_t selected) {
  const uint8_t profile = Settings::activeProfile();
  for (uint8_t i = 0; i < Settings::COUNT; ++i) {
    char value[24];
    Settings::format(profile, i, value, sizeof value);
    Widgets::settingRow(parent, i * 24, 404, Settings::name(i), value,
                         i == selected,
                         profile != 0 && profile <= Settings::PROFILE_MAX);
  }
}

} // namespace ThetaGP::Ui::Pages
