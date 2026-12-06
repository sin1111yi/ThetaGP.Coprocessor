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

// What the profile level says: the names the store carries, the profile's own
// menu, and the settings a profile holds. Text only -- nothing here holds an
// object.

#pragma once

#include <cstddef>
#include <cstdint>

namespace ThetaGP::Ui::Profile::Data {

// The lines one window carries, and the menu's own count.
inline constexpr int kRows = 4;
enum Row : uint8_t { Name, State, Activate, Mapping, Options, Lighting };
inline constexpr int kMenuRows = 6;

// Explicit IDs from profile.list, including the factory profile when present.
inline constexpr int kNamesMax = 17; // Sixteen stored profiles and New.

// Without a list, only the known active profile is shown. A count is not a list.
uint8_t profileCount(void);
uint8_t profileId(uint8_t index);
bool listComplete();
bool isFactory(uint8_t index);
bool isNew(uint8_t index);
uint8_t nameCount(void);
void nameLabel(uint8_t index, char *out, size_t cap);
bool isActive(uint8_t index);

// The lines the column carries, for the profile the menu is open on.
void menuBlock(uint8_t name, char out[kRows][2][40], int top);

} // namespace ThetaGP::Ui::Profile::Data
