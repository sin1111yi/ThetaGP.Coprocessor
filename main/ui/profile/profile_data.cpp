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

#include "ui/profile/profile_data.h"

#include <algorithm>
#include <cstdio>

#include "ui/model.h"
#include "ui/settings.h"

namespace ThetaGP::Ui::Profile::Data {

namespace {

const char *const kMenuNames[kMenuRows] = {
    "NAME", "STATE", "MAPPING", "OPTIONS", "LIGHTING"};

void menuLine(uint8_t name, int row, char label[40], char value[40]) {
  std::snprintf(label, 40, "%s", kMenuNames[row]);
  if (isPlus(name)) {
    std::snprintf(value, 40, "%s", row == 0 ? "New" : "--");
    return;
  }
  switch (row) {
  case 0:
    nameLabel(name, value, 40);
    break;
  case 1:
    std::snprintf(value, 40, "%s", isFactory(name) ? "Read-only"
                                    : isActive(name) ? "In use" : "Stored");
    break;
  case 2:
  case 3:
    std::snprintf(value, 40, "%s", LV_SYMBOL_RIGHT);
    break;
  default:
    std::snprintf(value, 40, "%s", "--");
    break;
  }
}

} // namespace

uint8_t profileCount() {
  static_assert(Settings::PROFILE_MAX + 2 == kNamesMax);
  return (uint8_t)std::min<uint32_t>(model().profile_count,
                                    Settings::PROFILE_MAX);
}

bool isFactory(uint8_t index) { return index == 0; }

bool isPlus(uint8_t index) { return index == profileCount() + 1; }

uint8_t nameCount() { return profileCount() + 2; }

void nameLabel(uint8_t index, char *out, size_t cap) {
  const Model &m = model();
  if (isFactory(index)) {
    std::snprintf(out, cap, "%s", "Default");
  } else if (isPlus(index)) {
    std::snprintf(out, cap, "%s", "New profile");
  } else if (index == m.profile_id) {
    std::snprintf(out, cap, "%s", m.profile_name);
  } else {
    std::snprintf(out, cap, "Profile %u", (unsigned)index);
  }
}

bool isActive(uint8_t index) {
  return !isPlus(index) && index == model().profile_id;
}

void menuBlock(uint8_t name, char out[kRows][2][40], int top) {
  for (int i = 0; i < kRows; ++i) {
    const int row = top + i;
    if (row >= 0 && row < kMenuRows) {
      menuLine(name, row, out[i][0], out[i][1]);
    } else {
      out[i][0][0] = out[i][1][0] = '\0';
    }
  }
}

} // namespace ThetaGP::Ui::Profile::Data
