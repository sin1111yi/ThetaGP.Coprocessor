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

// The common 420x140 page: header and 108px body, without a hint footer.
lv_obj_t *pageFrame(lv_obj_t *root, const char *title,
                    const char *context);
void settingRow(lv_obj_t *parent, int y, int width, const char *label,
                const char *value, bool focused, bool enabled = true,
                bool indexed = false, int height = 22, bool compact = false);

} // namespace ThetaGP::Ui::Widgets
