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

#include "ui/settings.h"

namespace ThetaGP::Ui::Profile::Popup {

namespace {
Settings::Editor s_options;
Settings::MappingEditor s_mapping;
} // namespace

void open(lv_obj_t *parent, uint8_t profile, const char *context,
          bool mapping) {
  close();
  if (mapping) {
    s_mapping.open(parent, profile);
  } else {
    s_options.open(parent, profile, context);
  }
}

bool isOpen() { return s_options.isOpen() || s_mapping.isOpen(); }

void move(int step) {
  if (s_options.isOpen()) {
    s_options.move(step);
  } else {
    s_mapping.move(step);
  }
}

void enter() {
  if (s_options.isOpen()) {
    s_options.accept();
  } else {
    s_mapping.accept();
  }
}

void back() {
  if (s_options.isOpen()) {
    s_options.back();
  } else {
    s_mapping.back();
  }
}

void foreground() {
  s_options.foreground();
  s_mapping.foreground();
}

void close() {
  s_options.close();
  s_mapping.close();
}

} // namespace ThetaGP::Ui::Profile::Popup
