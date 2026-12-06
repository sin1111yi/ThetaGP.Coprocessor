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
    "NAME", "STATE", "ACTIVATE", "MAPPING", "OPTIONS", "RGB STRIP"};

void menuLine(uint8_t name, int row, char label[40], char value[40]) {
  std::snprintf(label, 40, "%s", kMenuNames[row]);
  switch (row) {
  case Name:
    nameLabel(name, value, 40);
    break;
  case State:
    std::snprintf(value, 40, "%s", isFactory(name) ? "Read-only"
                                    : isActive(name) ? "In use" : "Stored");
    break;
  case Activate:
    std::snprintf(label, 40, "%s", isActive(name) ? "ACTIVE" : "ACTIVATE");
    std::snprintf(value, 40, "%s", isActive(name) ? LV_SYMBOL_OK
                                                : LV_SYMBOL_RIGHT);
    break;
  case Mapping:
  case Options:
  case Lighting:
    std::snprintf(value, 40, "%s", LV_SYMBOL_RIGHT);
    break;
  default:
    std::snprintf(value, 40, "%s", "--");
    break;
  }
}

} // namespace

uint8_t profileCount() {
  return model().listed_profiles ? model().listed_profiles : 1;
}

uint8_t profileId(uint8_t index) {
  if (index >= profileCount()) {
    return UINT8_MAX;
  }
  return model().listed_profiles ? model().profiles[index].id
                                : Settings::activeProfile();
}

bool listComplete() { return model().listed_profiles != 0; }

bool isFactory(uint8_t index) { return profileId(index) == 0; }

bool isNew(uint8_t index) { return index == profileCount(); }

uint8_t nameCount() { return profileCount() + 1; }

void nameLabel(uint8_t index, char *out, size_t cap) {
  const Model &m = model();
  if (isNew(index)) {
    std::snprintf(out, cap, "%s", "+ NEW PROFILE");
  } else if (isFactory(index)) {
    std::snprintf(out, cap, "%s", "Default");
  } else if (profileId(index) == m.profile_id) {
    std::snprintf(out, cap, "%s", m.profile_name);
  } else if (m.listed_profiles && index < m.listed_profiles) {
    std::snprintf(out, cap, "%s", m.profiles[index].name);
  } else {
    std::snprintf(out, cap, "--");
  }
}

bool isActive(uint8_t index) {
  return profileId(index) == model().profile_id;
}

void menuBlock(uint8_t name, char out[kRows][2][40], int top) {
  if (isNew(name)) {
    const char *labels[] = {"ACTION", "SOURCE", "SLOTS", ""};
    const char *values[] = {"Create profile", "Existing profile", "", ""};
    for (int i = 0; i < kRows; ++i) {
      std::snprintf(out[i][0], 40, "%s", labels[i]);
      std::snprintf(out[i][1], 40, "%s", values[i]);
    }
    if (listComplete()) {
      unsigned users = 0;
      for (uint8_t i = 0; i < model().listed_profiles; ++i) {
        users += model().profiles[i].id != 0;
      }
      std::snprintf(out[2][1], 40, "%u free", 15 - users);
    } else {
      std::snprintf(out[2][1], 40, "%s", "Unknown");
    }
    return;
  }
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
