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

#include <cstdint>

#include "lvgl.h"
#include "ui/widgets/indexed_label.h"

namespace ThetaGP::Ui::Widgets {

// Specs are copied on show(), including strings. Callers may use stack data.
struct DialogRow {
  uint16_t id;
  const char *label;
  const char *value = "";
  bool checked = false;
  bool enabled = true;
  bool indexed = false;
};

enum class DialogKind : uint8_t { List, Number, Confirm, Message };

struct DialogSpec {
  const char *title;
  const char *context = "";
  const DialogRow *rows = nullptr;
  uint8_t count = 0;
  uint8_t selected = 0;
  DialogKind kind = DialogKind::List;
  int value = 0;
  int minimum = 0;
  int maximum = 100;
  int step = 5;
  const char *unit = "";
  const char *message = "";
};

// A presentation and focus component. Pages own business state and decide
// what accepting or cancelling means; this class never writes the model.
class Dialog {
public:
  static constexpr uint8_t CAPACITY = 33;

  void open(lv_obj_t *parent);
  void show(const DialogSpec &spec);
  void move(int step);
  bool isOpen() const { return _overlay != nullptr; }
  bool canAccept() const;
  uint16_t selectedId() const;
  uint8_t selected() const { return _selected; }
  int value() const { return _value; }
  void foreground();
  void close();

private:
  struct Row {
    uint16_t id;
    char label[40];
    char value[32];
    bool checked;
    bool enabled;
    bool indexed;
  };

  void paint();
  lv_obj_t *_overlay = nullptr;
  lv_obj_t *_window = nullptr;
  lv_obj_t *_body = nullptr;
  IndexedLabel _title;
  lv_obj_t *_context = nullptr;
  Row _rows[CAPACITY] = {};
  uint8_t _count = 0;
  uint8_t _selected = 0;
  DialogKind _kind = DialogKind::List;
  int _value = 0;
  int _minimum = 0;
  int _maximum = 100;
  int _step = 5;
  char _unit[12] = {};
  char _message[80] = {};
};

} // namespace ThetaGP::Ui::Widgets
