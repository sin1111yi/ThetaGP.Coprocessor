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

// The main page: the names on the left, the rail in the middle, the chosen
// page's headline and supporting facts on the right. The pages themselves
// belong to the menu that shows them.

#pragma once

#include "lvgl.h"

namespace ThetaGP::Ui::Home {

// Fills `root` with the page. `free()` stops both springs before root is cleaned.
void build(lv_obj_t *root);
void free(void);

// Places the names and rail for the current spring position.
void layout(void);

// Repaints the column for the model as it now stands.
void refresh(void);

// The intended selection, available immediately even while the cards animate.
int selected(void);
void step(int step);

} // namespace ThetaGP::Ui::Home
