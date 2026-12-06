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

#include "ui/profile/profile_popup.h"

#include <cstdio>
#include <cstring>

#include "ui/profile/profile_actions.h"
#include "ui/settings.h"

namespace ThetaGP::Ui::Profile::Popup {

namespace {
Settings::Editor s_options;
Settings::MappingEditor s_mapping;
Widgets::Dialog s_action;
enum class Stage { Sources, CreateConfirm, ActivateConfirm, Waiting, Result };
Stage s_stage;
uint8_t s_profile;
uint32_t s_token;
char s_name[25];
char s_source[32];

void message(const char *title, const char *text) {
  Widgets::DialogSpec spec{title, Actions::context()};
  spec.kind = Widgets::DialogKind::Message;
  spec.message = text;
  s_action.show(spec);
}

void error(Actions::Error reason) {
  s_stage = Stage::Result;
  message("Not available", Actions::errorText(reason));
}

void sources() {
  s_stage = Stage::Sources;
  Widgets::DialogRow rows[16];
  uint8_t selected = 0;
  for (uint8_t i = 0; i < model().listed_profiles; ++i) {
    const auto &profile = model().profiles[i];
    rows[i] = {profile.id, profile.name, profile.id == 0 ? "Factory" : ""};
    if (profile.id == s_profile) selected = i;
  }
  s_action.show({"New profile", "COPY FROM", rows,
                 model().listed_profiles, selected});
}

void nextName() {
  // A display name only, not a reservation of an ID. The backend assigns ID.
  for (unsigned n = 1; n <= 17; ++n) {
    std::snprintf(s_name, sizeof s_name, "Profile %u", n);
    bool used = false;
    for (uint8_t i = 0; i < model().listed_profiles; ++i) {
      used |= std::strcmp(s_name, model().profiles[i].name) == 0;
    }
    if (!used) return;
  }
}

void confirm(bool creating) {
  char text[80];
  if (creating) {
    std::snprintf(text, sizeof text, "Create %s from %.24s?", s_name, s_source);
  } else {
    std::snprintf(text, sizeof text, "Activate %.24s?", s_name);
  }
  Widgets::DialogSpec spec{creating ? "Create profile?" : "Activate profile?",
                           Actions::context()};
  spec.kind = Widgets::DialogKind::Confirm;
  spec.message = text;
  s_action.show(spec);
}
} // namespace

void open(lv_obj_t *parent, uint8_t profile, const char *context,
          bool mapping, Settings::Group group) {
  close();
  if (mapping) {
    s_mapping.open(parent, profile);
  } else {
    s_options.open(parent, profile, context, -1, group);
  }
}

void create(lv_obj_t *parent) {
  close();
  s_action.open(parent);
  s_profile = model().listed_profiles ? model().profiles[0].id : 0;
  const auto reason = Actions::availability(Actions::Kind::Create, s_profile);
  if (reason != Actions::Error::None) {
    error(reason);
    return;
  }
  nextName();
  sources();
}

void activate(lv_obj_t *parent, uint8_t profile, const char *name) {
  if (profile == model().profile_id) return;
  close();
  s_action.open(parent);
  s_profile = profile;
  std::snprintf(s_name, sizeof s_name, "%s", name);
  const auto reason = Actions::availability(Actions::Kind::Activate, profile);
  if (reason != Actions::Error::None) {
    error(reason);
    return;
  }
  s_stage = Stage::ActivateConfirm;
  confirm(false);
}

bool isAction() { return s_action.isOpen(); }

bool isOpen() {
  return s_action.isOpen() || s_options.isOpen() || s_mapping.isOpen();
}

void refresh() {
  if (!s_action.isOpen() || s_stage != Stage::Waiting) return;
  const auto &status = Actions::status();
  if (status.request.token != s_token || status.state == Actions::State::Pending) {
    return;
  }
  s_stage = Stage::Result;
  if (status.state == Actions::State::Failed) {
    message("Operation failed", Actions::errorText(status.error));
  } else if (status.state == Actions::State::Succeeded) {
    char text[80];
    if (status.request.kind == Actions::Kind::Create) {
      std::snprintf(text, sizeof text,
          "%s created (ID %u).\nUse ACTIVATE to switch to it.", s_name,
          (unsigned)status.created);
      message("Profile created", text);
    } else {
      std::snprintf(text, sizeof text, "%s is now active.", s_name);
      message("Profile active", text);
    }
  }
}

void move(int step) {
  if (s_action.isOpen()) {
    if (s_stage != Stage::Waiting && s_stage != Stage::Result) {
      s_action.move(step);
    }
  } else if (s_options.isOpen()) {
    s_options.move(step);
  } else {
    s_mapping.move(step);
  }
}

void enter() {
  if (s_action.isOpen()) {
    if (s_stage == Stage::Result) {
      close();
    } else if (s_stage == Stage::Sources && s_action.canAccept()) {
      s_profile = (uint8_t)s_action.selectedId();
      const auto reason = Actions::availability(Actions::Kind::Create, s_profile);
      if (reason != Actions::Error::None) {
        error(reason);
        return;
      }
      for (uint8_t i = 0; i < model().listed_profiles; ++i) {
        if (model().profiles[i].id == s_profile) {
          std::snprintf(s_source, sizeof s_source, "%s", model().profiles[i].name);
        }
      }
      s_stage = Stage::CreateConfirm;
      confirm(true);
    } else if (s_stage == Stage::CreateConfirm ||
               s_stage == Stage::ActivateConfirm) {
      const bool creating = s_stage == Stage::CreateConfirm;
      if (!s_action.selected()) {
        if (creating) sources(); else close();
        return;
      }
      const bool sent = creating ? Actions::create(s_profile, s_name)
                                 : Actions::activate(s_profile);
      if (!sent) {
        error(Actions::status().state == Actions::State::Pending
                  ? Actions::Error::Busy : Actions::status().error);
        return;
      }
      s_token = Actions::status().request.token;
      s_stage = Stage::Waiting;
      message("Please wait", "Waiting for the operation result...");
    }
  } else if (s_options.isOpen()) {
    s_options.accept();
  } else {
    s_mapping.accept();
  }
}

void back() {
  if (s_action.isOpen()) {
    // Back before submission cancels. After submission it only dismisses the
    // window; the request remains in flight until a reply or timeout arrives.
    if (s_stage == Stage::CreateConfirm) sources(); else close();
  } else if (s_options.isOpen()) {
    s_options.back();
  } else {
    s_mapping.back();
  }
}

void foreground() {
  refresh();
  s_action.foreground();
  s_options.foreground();
  s_mapping.foreground();
}

void close() {
  s_action.close();
  s_options.close();
  s_mapping.close();
}

} // namespace ThetaGP::Ui::Profile::Popup
