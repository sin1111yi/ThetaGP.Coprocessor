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

// Drives the menu through a fixed script on a fake clock and prints a hash of
// the frame after every step, so two trees can be compared byte for byte: a
// refactor that keeps the picture prints the same numbers.
//
// The baseline is this program built against the tree it is compared with --
// `git worktree add <dir> <commit>` and the same script built there. Menu or
// script changes intentionally establish a new set of frame hashes.

#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "lvgl.h"
#include "ui/menu.h"
#include "profile_simulator.h"

using namespace ThetaGP::Ui;

namespace {

uint32_t s_now;
uint8_t *s_buf;

uint32_t tick() { return s_now; }

void flush(lv_display_t *display, const lv_area_t *, uint8_t *) {
  lv_display_flush_ready(display);
}

uint64_t hash() {
  uint64_t h = 1469598103934665603ull;
  for (int i = 0; i < 428 * 156 * 2; ++i) {
    h ^= s_buf[i];
    h *= 1099511628211ull;
  }
  return h;
}

int s_line;

void run(const char *what, int ms) {
  for (int t = 0; t < ms; t += 10) {
    s_now += 10;
    lv_timer_handler();
    ThetaGP::Simulate::Profiles::tick();
    std::printf("%04d %-10s +%3d %016llx\n", s_line, what, t,
                (unsigned long long)hash());
  }
  ++s_line;
}

void home(uint8_t card) {
  // A popup, profile menu and profile list each consume a Back. Bound this
  // explicitly so a navigation regression fails instead of looping forever.
  for (int i = 0; i < 8 && Menu::screen().page != Menu::PageId::Menu; ++i) {
    Menu::back();
    run("back", 60);
  }
  if (Menu::screen().page != Menu::PageId::Menu) {
    std::fprintf(stderr, "compare: could not return home\n");
    std::exit(1);
  }
  for (int i = 0; i < 5 && Menu::screen().item != card; ++i) {
    Menu::next();
    run("next", 520);
  }
  if (Menu::screen().item != card) {
    std::fprintf(stderr, "compare: could not select card %u\n", card);
    std::exit(1);
  }
}

} // namespace

int main(int argc, char **argv) {
  const bool extra = argc > 1;

  s_buf = (uint8_t *)std::calloc(1, 428 * 156 * 2);
  lv_init();
  lv_tick_set_cb(tick);
  lv_display_t *display = lv_display_create(428, 156);
  lv_display_set_flush_cb(display, flush);
  lv_display_set_buffers(display, s_buf, NULL, 428 * 156 * 2,
                         LV_DISPLAY_RENDER_MODE_FULL);

  Menu::init();
  Menu::setLink(false);
  Menu::setProfile(1, 3, "Main");
  Menu::setReportHz(8000);
  Menu::setInputCount(4);
  const Model::ProfileEntry profiles[] = {
      {0, "Default"}, {1, "Main"}, {7, "Racing"}};
  Menu::setProfileList(profiles, 3);
  ThetaGP::Simulate::Profiles::init();
  run("splash", 3200);

#define K(f, ms)                                                               \
  do {                                                                         \
    Menu::f();                                                                 \
    run(#f, ms);                                                               \
  } while (0)

  for (int i = 0; i < 6; ++i) {
    K(next, 520); // round the home cards, wrapping
  }
  K(prev, 520);
  K(prev, 520);
  K(next, 120);
  K(next, 90);
  K(prev, 60);
  K(next, 700); // moves made during moves
  Menu::setLink(true);
  run("link", 60);
  Menu::setPeer("ThetaGP-H743B", "1.2.3");
  run("peer", 60);
  Menu::setReportHz(4000);
  run("hz", 60);
  Menu::setProfile(7, 3, "Racing");
  run("profile", 60);

  // every card of the home page, and what is behind it
  for (int card = 0; card < 5; ++card) {
    home((uint8_t)card);
    K(enter, 60);
    if (card == 0) {
      Menu::setLink(false);
      run("link", 30);
      Menu::setReportHz(1000);
      run("hz", 30);
      Menu::setLink(true);
      run("link", 30);
    }
    if (card == 1) {
      K(enter, 60); // USB mode choices, including sparse protocol values.
      K(prev, 30);
      K(prev, 30);
      K(back, 60); // Cancel the mode choice.
      for (int i = 0; i < 4; ++i) {
        K(next, 30);
      }
      K(enter, 60); // Log level.
      K(next, 30);
      K(enter, 60);
      K(next, 30);
      K(enter, 60); // Press debounce numeric editor.
      K(next, 30);
      K(enter, 60);
    }
    if (card == 2) {
      K(next, 120);
      K(next, 90);
      K(prev, 60);
      K(next, 700);
      K(enter, 60);
      for (int i = 0; i < 5; ++i) {
        K(prev, 30);
      }
      K(enter, 60); // Confirm a remap.
    }
    if (card == 3) {
      // Explicit IDs, profile menu, options and a separate lighting group.
      K(next, 150);
      K(next, 520);
      K(enter, 60);
      K(next, 60); // State.
      K(next, 60); // Activate.
      K(next, 60); // Mapping.
      K(enter, 60);
      K(next, 40);
      K(enter, 40); // One input's targets.
      K(prev, 40);
      K(back, 40);
      K(back, 40);
      K(next, 60); // Options.
      K(enter, 60);
      K(next, 40); // SOCD.
      K(enter, 40);
      K(prev, 40);
      K(enter, 40);
      K(back, 40);
      K(next, 60); // Lighting.
      K(enter, 60);
      K(next, 40); // Brightness.
      K(enter, 40);
      K(prev, 40);
      K(enter, 40);
      K(back, 40);
      Menu::setReportHz(2000);
      run("hz", 40);
      Menu::setProfile(1, 3, "Main");
      run("profile", 40);
      if (extra) {
        Menu::setLink(false);
        run("link", 40);
        Menu::setLink(true);
        run("link", 40);
      }
    }
  }
  home(3);
  K(enter, 60);
  for (int i = 0; i < 4; ++i) K(prev, 30);
  for (int i = 0; i < 3; ++i) K(next, 30);
  K(enter, 60); // New -> sources.
  K(next, 40); // Copy Main.
  K(enter, 40);
  K(next, 40); // Confirm creation.
  K(enter, 400); // Includes delayed simulated acknowledgement.
  K(enter, 60); // Close result -> newly created profile.
  K(enter, 60); // Profile menu.
  K(next, 40);
  K(next, 40); // Activate.
  K(enter, 40);
  K(next, 40);
  K(enter, 400);
  home(0);

  const Menu::Screen screen = Menu::screen();
  std::printf("end page %d item %d intro %d\n", (int)screen.page,
              (int)screen.item, (int)Menu::introDone());
  return 0;
}
