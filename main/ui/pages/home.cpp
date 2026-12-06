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

#include "ui/pages/home.h"

#include <cmath>
#include <cstdio>

#include "build_info.h"
#include "ui/menu.h"
#include "ui/settings.h"
#include "ui/spring.h"
#include "ui/theme.h"

namespace ThetaGP::Ui::Home {

using Theme::colour;
using Theme::fill;
using Theme::surface;
using Theme::text;

// The page is three columns: names on the left, a rail in the middle, the
// chosen page's summary on the right. The names travel along an arc as they
// move and wrap around at either end; the rail stays where it is.
//
// Every column is centred on the page's own middle, so the space above the top
// card and below the bottom card is the same, and so is the rail's.
#define CARD_COUNT  5
#define HOME_CARD_W 156
#define HOME_CARD_H 38
#define HOME_PITCH  40
#define HOME_CENTER 70
#define HOME_CURVE  22
#define HOME_VIS    1.35f

// The bar's amber thumb and the dark rail it runs on.
#define RAIL_X      176
#define RAIL_Y      12
#define RAIL_H      116
#define THUMB_H     20
#define THUMB       0xFDBA74
#define RAIL        0x3A2A1F

// One full-width headline, followed by up to three quieter facts. There is no
// panel outline or footer: space and typography establish the hierarchy.
#define PARAM_X     200
#define PARAM_W     215
#define PARAM_ROWS  3
#define PARAM_Y     10
#define PARAM_H     120

static const char *const ICONS[CARD_COUNT] = {
    LV_SYMBOL_EYE_OPEN, LV_SYMBOL_SETTINGS, LV_SYMBOL_KEYBOARD,
    LV_SYMBOL_DIRECTORY, LV_SYMBOL_FILE};

static float s_scroll;
// Input follows the destination, not a rounded intermediate animation frame.
// Keeping this unwrapped while moving also makes rapid wraparound reversible.
static int s_target;
static lv_obj_t *s_cards[CARD_COUNT];
static lv_obj_t *s_titles[CARD_COUNT];
static lv_obj_t *s_icons[CARD_COUNT];
static lv_obj_t *s_summary;
static lv_obj_t *s_caption;
static lv_obj_t *s_headline;
static lv_obj_t *s_keys[PARAM_ROWS];
static lv_obj_t *s_values[PARAM_ROWS];
static float s_summaryShift;
static lv_obj_t *s_thumb;

// ── the parameters column ──

struct Summary {
  const char *caption = "";
  char headline[128] = {};
  const char *keys[PARAM_ROWS] = {};
  char values[PARAM_ROWS][128] = {};
};

static void copy(char *out, size_t capacity, const char *value) {
  std::snprintf(out, capacity, "%s", value && value[0] ? value : "--");
}

// Telemetry is unknown while disconnected. Local previews deliberately read
// the same profile-scoped drafts as the editors, never a fictional board state.
static Summary summary(uint8_t item) {
  const Model &m = model();
  const uint8_t profile = Settings::activeProfile();
  const char *profileName = m.profile_id == 0 ? "Default" : m.profile_name;
  Summary out;

  switch (item) {
  case 0:
    out.caption = "MAIN BOARD LINK";
    copy(out.headline, sizeof out.headline, m.link ? "Connected" : "Waiting");
    out.keys[0] = "REPORT";
    out.keys[1] = "BOARD";
    out.keys[2] = "PROFILE";
    if (m.link && m.report_hz) {
      std::snprintf(out.values[0], sizeof out.values[0], "%u Hz",
                    (unsigned)m.report_hz);
    } else {
      copy(out.values[0], sizeof out.values[0], "--");
    }
    copy(out.values[1], sizeof out.values[1], m.link ? m.peer_id : "--");
    copy(out.values[2], sizeof out.values[2], m.link ? profileName : "--");
    break;
  case 1:
    out.caption = "INPUT / LOCAL PREVIEW";
    Settings::format(profile, Settings::InputMode,
                     out.headline, sizeof out.headline);
    out.keys[0] = "SOCD";
    out.keys[1] = "FOUR-WAY";
    out.keys[2] = "REPORT";
    Settings::format(profile, Settings::Socd,
                     out.values[0], sizeof out.values[0]);
    Settings::format(profile, Settings::FourWay,
                     out.values[1], sizeof out.values[1]);
    Settings::format(profile, Settings::ReportRate,
                     out.values[2], sizeof out.values[2]);
    break;
  case 2: {
    out.caption = "MAPPING / LOCAL PREVIEW";
    copy(out.headline, sizeof out.headline, profileName);
    out.keys[0] = "INPUTS";
    out.keys[1] = "ASSIGNED";
    out.keys[2] = "ACCESS";
    if (Settings::inputCount()) {
      std::snprintf(out.values[0], sizeof out.values[0], "%u",
                    (unsigned)Settings::inputCount());
    } else {
      copy(out.values[0], sizeof out.values[0], "--");
    }
    if (profile <= Settings::PROFILE_MAX && Settings::inputCount()) {
      unsigned changed = 0;
      for (uint8_t i = 0; i < Settings::inputCount(); ++i) {
        changed += Settings::mapping(profile, i) != Settings::UNMAPPED;
      }
      std::snprintf(out.values[1], sizeof out.values[1], "%u", changed);
    } else {
      copy(out.values[1], sizeof out.values[1], "--");
    }
    copy(out.values[2], sizeof out.values[2],
         profile > Settings::PROFILE_MAX ? "Unavailable"
         : profile ? "Editable" : "Read-only");
    break;
  }
  case 3:
    out.caption = "ACTIVE PROFILE";
    copy(out.headline, sizeof out.headline, profileName);
    out.keys[0] = "PROFILE ID";
    out.keys[1] = "STORED";
    out.keys[2] = "DEFAULT";
    std::snprintf(out.values[0], sizeof out.values[0], "%u",
                  (unsigned)m.profile_id);
    std::snprintf(out.values[1], sizeof out.values[1], "%u",
                  (unsigned)m.profile_count);
    copy(out.values[2], sizeof out.values[2], "Read-only");
    break;
  default:
    out.caption = "PANEL FIRMWARE";
    copy(out.headline, sizeof out.headline, BuildInfo::VERSION);
    out.keys[0] = "MAIN FW";
    out.keys[1] = "CHIP";
    out.keys[2] = "DISPLAY";
    copy(out.values[0], sizeof out.values[0], m.link ? m.peer_version : "--");
    copy(out.values[1], sizeof out.values[1], "ESP32-S3");
    copy(out.values[2], sizeof out.values[2], "428 x 156");
    break;
  }
  return out;
}

static void summary_fill() {
  const Summary info = summary((uint8_t)selected());
  lv_label_set_text(s_caption, info.caption);
  const lv_font_t *font = &lv_font_montserrat_20;
  lv_point_t size;
  lv_text_get_size(&size, info.headline, font, 0, 0, LV_COORD_MAX,
                   LV_TEXT_FLAG_NONE);
  if (size.x > PARAM_W) {
    font = &lv_font_montserrat_14;
  }
  lv_obj_set_style_text_font(s_headline, font, 0);
  lv_label_set_text(s_headline, info.headline);
  for (int i = 0; i < PARAM_ROWS; ++i) {
    lv_label_set_text(s_keys[i], info.keys[i] ? info.keys[i] : "");
    lv_label_set_text(s_values[i], info.values[i]);
  }
}

static void summary_shift(void *, float value) {
  s_summaryShift = value;
  lv_obj_set_y(s_summary, (int)std::lround(value));
}

static void summary_show() {
  Spring::stop(&s_summaryShift);
  summary_fill();
  summary_shift(nullptr, 0);
}

// The shortest distance from item i to the mark, so a step over either end
// travels one place rather than the whole column.
static float rel(int i) {
  float away = (float)i - s_scroll;
  while (away > CARD_COUNT / 2.0f) {
    away -= CARD_COUNT;
  }
  while (away < -CARD_COUNT / 2.0f) {
    away += CARD_COUNT;
  }
  return away;
}

int selected(void) {
  int index = s_target % CARD_COUNT;
  if (index < 0) {
    index += CARD_COUNT;
  }
  return index;
}

void layout(void) {
  const int chosen = selected();

  for (int i = 0; i < CARD_COUNT; ++i) {
    const float away = rel(i);
    const float far = away < 0 ? -away : away;
    lv_obj_t *card = s_cards[i];

    if (far > HOME_VIS) {
      lv_obj_add_flag(card, LV_OBJ_FLAG_HIDDEN);
      continue;
    }
    lv_obj_remove_flag(card, LV_OBJ_FLAG_HIDDEN);

    const int bend = (int)(HOME_CURVE * away * away);
    lv_obj_set_pos(card, 6 - bend,
                   HOME_CENTER - HOME_CARD_H / 2 + (int)(away * HOME_PITCH));
    lv_obj_set_style_opa(card, (lv_opa_t)(255 - (int)(95 * far)), 0);

    const bool on = i == chosen;
    fill(card, on ? Theme::SURFACE_HI : Theme::SURFACE);
    lv_obj_set_style_border_width(card, on ? 0 : 1, 0);
    lv_obj_set_style_text_color(s_titles[i],
                                colour(on ? Theme::TEXT : Theme::MUTED), 0);
    lv_obj_set_style_text_color(s_icons[i],
                                colour(on ? Theme::ACCENT : Theme::MUTED), 0);
  }

  // The thumb stops at the ends of the rail: the spring is for the cards, not
  // for running past the first or last place.
  float t = s_scroll / (float)(CARD_COUNT - 1);
  if (t < 0) {
    t = 0;
  }
  if (t > 1) {
    t = 1;
  }
  lv_obj_set_y(s_thumb, (int)(t * (RAIL_H - THUMB_H)));
}

// ── the page ──

void build(lv_obj_t *root) {
  s_target = selected();
  s_scroll = (float)selected();

  // The cards read as labels rather than as sentences: upper case, and the
  // words standing clear of the icon.
  static const char *const TITLES[CARD_COUNT] = {
      "MONITOR", "OPTIONS", "MAPPING", "PROFILES", "ABOUT"};

  for (int i = 0; i < CARD_COUNT; ++i) {
    lv_obj_t *card = surface(root, 0, 0, HOME_CARD_W, HOME_CARD_H);
    lv_obj_set_style_radius(card, 8, 0);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    s_icons[i] =
        text(card, ICONS[i], &lv_font_montserrat_14, Theme::ACCENT, 24, 11, 18);
    s_titles[i] = text(card, TITLES[i], &lv_font_montserrat_14, Theme::TEXT, 56,
                       11, HOME_CARD_W - 62);
    s_cards[i] = card;
  }

  lv_obj_t *viewport = lv_obj_create(root);
  lv_obj_remove_style_all(viewport);
  lv_obj_set_pos(viewport, PARAM_X, PARAM_Y);
  lv_obj_set_size(viewport, PARAM_W, PARAM_H);
  lv_obj_remove_flag(viewport, LV_OBJ_FLAG_SCROLLABLE);
  s_summary = lv_obj_create(viewport);
  lv_obj_remove_style_all(s_summary);
  lv_obj_set_size(s_summary, PARAM_W, PARAM_H);
  lv_obj_remove_flag(s_summary, LV_OBJ_FLAG_SCROLLABLE);
  s_caption = text(s_summary, "", &lv_font_montserrat_12, Theme::MUTED,
                    0, 0, PARAM_W);
  s_headline = text(s_summary, "", &lv_font_montserrat_20, Theme::TEXT,
                     0, 20, PARAM_W);
  lv_label_set_long_mode(s_headline, LV_LABEL_LONG_DOT);
  lv_obj_set_height(s_headline, 24);
  for (int i = 0; i < PARAM_ROWS; ++i) {
    s_keys[i] = text(s_summary, "", &lv_font_montserrat_12, Theme::MUTED,
                      0, 64 + i * 20, 84);
    s_values[i] = text(s_summary, "", &lv_font_montserrat_12, Theme::TEXT,
                        87, 64 + i * 20, PARAM_W - 87);
    lv_label_set_long_mode(s_values[i], LV_LABEL_LONG_DOT);
    lv_obj_set_height(s_values[i], 14);
    lv_obj_set_style_text_align(s_values[i], LV_TEXT_ALIGN_RIGHT, 0);
  }
  summary_show();

  lv_obj_t *track = lv_obj_create(root);
  lv_obj_remove_style_all(track);
  lv_obj_set_pos(track, RAIL_X, RAIL_Y);
  lv_obj_set_size(track, 2, RAIL_H);
  lv_obj_set_style_radius(track, 1, 0);
  fill(track, RAIL);
  lv_obj_remove_flag(track, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(track, LV_OBJ_FLAG_SCROLLABLE);

  s_thumb = lv_obj_create(track);
  lv_obj_remove_style_all(s_thumb);
  lv_obj_set_pos(s_thumb, 0, 0);
  lv_obj_set_size(s_thumb, 2, THUMB_H);
  lv_obj_set_style_radius(s_thumb, 1, 0);
  fill(s_thumb, THUMB);
}

void free(void) {
  Spring::stop(&s_scroll);
  Spring::stop(&s_summaryShift);
  s_target = selected();
  s_scroll = (float)s_target;
  s_summary = nullptr;
}

// The spring's position is where the column is: the cards and the thumb are
// laid out for it at every frame.
static void scrolled(void *key, float value) {
  (void)key;
  s_scroll = value;
  layout();
}

static void arrived(void *key) {
  (void)key;
  s_target = selected();
  s_scroll = (float)s_target;
  layout();
}

void step(int step) {
  s_target += step;
  summary_fill();
  Spring::run(&s_summaryShift, Spring::COLUMN, step > 0 ? 24.0f : -24.0f,
               0, summary_shift);
  Spring::run(&s_scroll, Spring::CARDS, s_scroll, (float)s_target,
              scrolled, arrived);
}

void refresh(void) {
  // Repaint the intended destination even during an interrupted card spring.
  summary_show();
  layout();
}

} // namespace ThetaGP::Ui::Home
