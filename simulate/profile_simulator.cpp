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

#include "profile_simulator.h"

#include <algorithm>
#include <cstdio>

#include "lvgl.h"
#include "ui/profile/profile_actions.h"
#include "ui/settings.h"

namespace ThetaGP::Simulate::Profiles {
namespace {
namespace Actions = Ui::Profile::Actions;
Actions::Request s_request;
bool s_pending;
uint32_t s_started;
}

void init() {
  s_pending = false;
  Actions::configure(Actions::Backend::Simulator);
}

void tick() {
  if (Actions::backend() != Actions::Backend::Simulator) return;
  Actions::tick();
  if (!s_pending && Actions::take(s_request)) {
    s_pending = true;
    s_started = lv_tick_get();
  }
  if (!s_pending || lv_tick_elaps(s_started) < 250) return;
  s_pending = false;
  const auto &status = Actions::status();
  if (status.state != Actions::State::Pending ||
      status.request.token != s_request.token) return;

  Ui::Model::ProfileEntry entries[16];
  uint8_t count = Ui::model().listed_profiles;
  uint8_t active = (uint8_t)Ui::model().profile_id;
  std::copy_n(Ui::model().profiles, count, entries);
  uint8_t created = UINT8_MAX;
  if (s_request.kind == Actions::Kind::Activate) {
    active = s_request.profile;
  } else {
    if (count >= 16) {
      Actions::fail(s_request.token, Actions::Error::Full);
      return;
    }
    for (uint8_t id = 1; id <= 15; ++id) {
      bool used = false;
      for (uint8_t i = 0; i < count; ++i) used |= entries[i].id == id;
      if (!used) { created = id; break; }
    }
    entries[count].id = created;
    std::snprintf(entries[count].name, sizeof entries[count].name,
                  "%s", s_request.name);
    ++count;
    std::sort(entries, entries + count, [](const auto &a, const auto &b) {
      return a.id < b.id;
    });
  }
  if (Actions::complete(s_request.token, entries, count, active, created) &&
      s_request.kind == Actions::Kind::Create) {
    // Only a preview fixture is copied here. A production adapter must copy
    // the complete stored body, including fields this small UI never edits.
    Ui::Settings::copyPreview(s_request.profile, created);
    Ui::Menu::refresh();
  }
}
} // namespace ThetaGP::Simulate::Profiles
