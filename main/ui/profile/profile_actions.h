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

#include "ui/model.h"

namespace ThetaGP::Ui::Profile::Actions {

// UI intents, not a wire format. The app/protocol adapter is the consumer;
// UART speaks Coprocessor messages, never a Toolkit/CDC request envelope.
enum class Backend : uint8_t { Unavailable, Simulator, Coprocessor };
enum class Kind : uint8_t { Create, Activate };
enum class State : uint8_t { Idle, Pending, Succeeded, Failed };
enum class Error : uint8_t {
  None, Unavailable, Disconnected, ListUnknown, Full, Missing, Busy,
  Timeout, Rejected, InvalidReply, RefreshRequired
};

struct Request {
  uint32_t token = 0;
  Kind kind = Kind::Activate;
  uint8_t profile = 0; // Source for Create; target for Activate.
  char name[25] = {};
};

struct Status {
  State state = State::Idle;
  Error error = Error::None;
  Request request;
  uint8_t created = UINT8_MAX;
};

void configure(Backend backend);
Backend backend();
const char *context();
const char *errorText(Error error);
const Status &status();
Error availability(Kind kind, uint8_t profile);
bool create(uint8_t source, const char *name);
bool activate(uint8_t profile);

// All functions run on the UI-owning task, under the same lock as Menu.
// One request in flight. Taking it does not acknowledge or change the model.
bool take(Request &request);
void tick();
void fail(uint32_t token, Error error);
// Success includes an authoritative refreshed list. IDs, active selection and
// count are published together, only after matching the pending request.
bool complete(uint32_t token, const Model::ProfileEntry *profiles,
              uint8_t count, uint8_t active, uint8_t created = UINT8_MAX);

} // namespace ThetaGP::Ui::Profile::Actions
