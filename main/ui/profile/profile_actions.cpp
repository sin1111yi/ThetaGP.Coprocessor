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

#include "ui/profile/profile_actions.h"

#include <cstdio>
#include <cstring>

#include "lvgl.h"
#include "ui/menu.h"

namespace ThetaGP::Ui::Profile::Actions {
namespace {
constexpr uint32_t kTimeout = 3000;
Backend s_backend = Backend::Unavailable;
Status s_status;
uint32_t s_token;
uint32_t s_started;
bool s_taken;
bool s_uncertain;
uint32_t s_uncertainRevision;

bool listed(uint8_t id) {
  for (uint8_t i = 0; i < model().listed_profiles; ++i) {
    if (model().profiles[i].id == id) return true;
  }
  return false;
}

bool begin(Kind kind, uint8_t profile, const char *name) {
  if (s_status.state == State::Pending) return false;
  s_status = {};
  if (++s_token == 0) ++s_token;
  s_status.request.token = s_token;
  s_status.request.kind = kind;
  s_status.request.profile = profile;
  s_status.error = availability(kind, profile);
  if (kind == Kind::Create && (!name || !name[0] || std::strlen(name) > 24)) {
    s_status.error = Error::Rejected;
  }
  if (s_status.error != Error::None) {
    s_status.state = State::Failed;
    return false;
  }
  std::snprintf(s_status.request.name, sizeof s_status.request.name,
                "%s", name ? name : "");
  s_status.state = State::Pending;
  s_started = lv_tick_get();
  s_taken = false;
  return true;
}
} // namespace

void configure(Backend backend) {
  s_backend = backend;
  if (s_status.state == State::Pending) {
    fail(s_status.request.token, Error::Disconnected);
  }
}

Backend backend() { return s_backend; }
const Status &status() { return s_status; }
const char *context() {
  return s_backend == Backend::Simulator ? "Simulator"
      : s_backend == Backend::Coprocessor ? "Main board" : "Unavailable";
}

const char *errorText(Error error) {
  switch (error) {
  case Error::Unavailable: return "Profile commands are not connected yet.";
  case Error::Disconnected: return "Main board disconnected. Nothing confirmed.";
  case Error::ListUnknown: return "Waiting for the complete profile list.";
  case Error::Full: return "All 15 user profile slots are occupied.";
  case Error::Missing: return "That profile is no longer available.";
  case Error::Busy: return "Another profile operation is still pending.";
  case Error::Timeout: return "No reply. Refresh board state before retrying.";
  case Error::InvalidReply: return "Unexpected reply. Refresh board state.";
  case Error::RefreshRequired: return "Refresh the profile list before trying again.";
  default: return "The operation was refused. No change confirmed.";
  }
}

Error availability(Kind kind, uint8_t profile) {
  if (s_status.state == State::Pending) return Error::Busy;
  if (s_backend == Backend::Unavailable) return Error::Unavailable;
  if (s_backend == Backend::Coprocessor && !model().link) {
    return Error::Disconnected;
  }
  if (s_uncertain && model().profile_revision == s_uncertainRevision) {
    return Error::RefreshRequired;
  }
  if (!model().listed_profiles || !listed(0)) return Error::ListUnknown;
  if (!listed(profile)) return Error::Missing;
  if (kind == Kind::Create && model().listed_profiles >= 16) return Error::Full;
  return Error::None;
}

bool create(uint8_t source, const char *name) {
  return begin(Kind::Create, source, name);
}
bool activate(uint8_t profile) {
  if (profile == model().profile_id) return false;
  return begin(Kind::Activate, profile, nullptr);
}

bool take(Request &request) {
  tick();
  if (s_status.state != State::Pending || s_taken) return false;
  s_taken = true;
  request = s_status.request;
  return true;
}

void tick() {
  if (s_status.state != State::Pending) return;
  Error error = Error::None;
  if (s_backend == Backend::Coprocessor && !model().link) {
    error = Error::Disconnected;
  } else if (!listed(s_status.request.profile)) {
    error = Error::Missing;
  } else if (lv_tick_elaps(s_started) >= kTimeout) {
    error = Error::Timeout;
  }
  if (error != Error::None) fail(s_status.request.token, error);
}

void fail(uint32_t token, Error error) {
  if (s_status.state != State::Pending || token != s_status.request.token) return;
  s_status.state = State::Failed;
  s_status.error = error == Error::None ? Error::Rejected : error;
  if (error == Error::Timeout || error == Error::Disconnected ||
      error == Error::InvalidReply) {
    s_uncertain = true;
    s_uncertainRevision = model().profile_revision;
  }
  Menu::refresh();
}

bool complete(uint32_t token, const Model::ProfileEntry *profiles,
              uint8_t count, uint8_t active, uint8_t created) {
  tick();
  if (!s_taken || s_status.state != State::Pending ||
      token != s_status.request.token) return false;
  bool valid = profiles && count > 0 && count <= 16;
  bool foundCreated = false;
  if (valid) {
    for (uint8_t i = 0; i < count; ++i) {
      foundCreated |= profiles[i].id == created;
    }
  }
  if (s_status.request.kind == Kind::Activate) {
    valid &= active == s_status.request.profile && created == UINT8_MAX;
  } else {
    valid &= created > 0 && created <= 15 && !listed(created) && foundCreated;
  }
  if (!valid) {
    fail(token, Error::InvalidReply);
    return false;
  }
  s_status.state = State::Succeeded;
  s_status.created = created;
  if (!Menu::setProfiles(profiles, count, active)) {
    s_status.state = State::Pending;
    fail(token, Error::InvalidReply);
    return false;
  }
  return true;
}

} // namespace ThetaGP::Ui::Profile::Actions
