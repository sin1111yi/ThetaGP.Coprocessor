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
#include "ui/settings.h"

namespace ThetaGP::Ui::Profile::Popup {

// The profile supplies the scope; the shared editors own modal presentation.
void open(lv_obj_t *parent, uint8_t profile, const char *context,
          bool mapping = false,
          Settings::Group group = Settings::Group::Options);
void create(lv_obj_t *parent);
void activate(lv_obj_t *parent, uint8_t profile, const char *name);
bool isAction();
void refresh();
bool isOpen();
void move(int step);
void enter();
void back();
void foreground();
void close();

} // namespace ThetaGP::Ui::Profile::Popup
