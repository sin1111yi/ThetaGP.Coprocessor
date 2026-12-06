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

#include "ui/model.h"

#include <cstdio>
#include <cstring>

#include "ui/menu.h"

namespace ThetaGP::Ui {

namespace {

Model s_model;

// The board the link reports is the board the pages name, so the About page
// says where the screen it is on actually is.
char s_boardId[24] = "ThetaGP-H743";
char s_profileName[128] = "Main";

} // namespace

const Model &model() { return s_model; }

namespace Menu {

void setLink(bool up) {
  if (s_model.link == up) {
    return;
  }
  s_model.link = up;
  refresh();
}

void setReportHz(uint32_t hz) {
  if (hz == s_model.report_hz) {
    return;
  }
  s_model.report_hz = hz;
  refresh();
}

void setPeer(const char *id, const char *version) {
  const bool changed =
      (id != nullptr && std::strcmp(id, s_model.peer_id) != 0) ||
      (version != nullptr &&
       std::strcmp(version, s_model.peer_version) != 0);
  setBoard(id);
  if (id != NULL) {
    std::strncpy(s_model.peer_id, id, sizeof s_model.peer_id - 1);
    s_model.peer_id[sizeof s_model.peer_id - 1] = '\0';
  }
  if (version != NULL) {
    std::strncpy(s_model.peer_version, version,
                 sizeof s_model.peer_version - 1);
    s_model.peer_version[sizeof s_model.peer_version - 1] = '\0';
  }
  if (changed) {
    refresh();
  }
}

void setProfile(uint32_t id, uint32_t count, const char *name) {
  const bool same =
      id == s_model.profile_id && count == s_model.profile_count &&
      (name == NULL || std::strcmp(name, s_model.profile_name) == 0);
  if (same) {
    return;
  }
  s_model.profile_id = id;
  s_model.profile_count = count;
  if (name != NULL && name != s_profileName) {
    std::strncpy(s_profileName, name, sizeof s_profileName - 1);
    s_profileName[sizeof s_profileName - 1] = '\0';
    s_model.profile_name = s_profileName;
  }
  refresh();
}

void setInputCount(uint8_t count) {
  if (count > 32 || count == s_model.input_count) {
    return;
  }
  s_model.input_count = count;
  refresh();
}

void setProfileList(const Model::ProfileEntry *entries, uint8_t count) {
  if (count > 16 || (!entries && count)) {
    return;
  }
  for (uint8_t i = 0; i < count; ++i) {
    if (entries[i].id > 15) {
      return;
    }
    for (uint8_t j = 0; j < i; ++j) {
      if (entries[i].id == entries[j].id) {
        return;
      }
    }
  }
  s_model.listed_profiles = count;
  ++s_model.profile_revision;
  for (uint8_t i = 0; i < count; ++i) {
    s_model.profiles[i] = entries[i];
    s_model.profiles[i].name[sizeof s_model.profiles[i].name - 1] = '\0';
  }
  refresh();
}

void setBoard(const char *id) {
  if (id == NULL || id[0] == '\0') {
    return;
  }
  std::strncpy(s_boardId, id, sizeof s_boardId - 1);
  s_boardId[sizeof s_boardId - 1] = '\0';
  s_model.board = s_boardId;
}

bool setProfiles(const Model::ProfileEntry *entries, uint8_t count,
                 uint8_t active) {
  if (!entries || !count || count > 16) return false;
  int selected = -1;
  bool factory = false;
  for (uint8_t i = 0; i < count; ++i) {
    if (entries[i].id > 15) return false;
    factory |= entries[i].id == 0;
    if (entries[i].id == active) selected = i;
    for (uint8_t j = 0; j < i; ++j) {
      if (entries[j].id == entries[i].id) return false;
    }
  }
  if (selected < 0 || !factory) return false;
  for (uint8_t i = 0; i < count; ++i) {
    s_model.profiles[i] = entries[i];
    s_model.profiles[i].name[sizeof s_model.profiles[i].name - 1] = '\0';
  }
  s_model.listed_profiles = count;
  ++s_model.profile_revision;
  s_model.profile_count = count;
  s_model.profile_id = active;
  std::snprintf(s_profileName, sizeof s_profileName, "%s",
                s_model.profiles[selected].name);
  s_model.profile_name = s_profileName;
  refresh();
  return true;
}

} // namespace Menu

} // namespace ThetaGP::Ui
