# ThetaGP.Coprocessor

<p align="center">
  <img src="asset/thetagp-logo.png" alt="ThetaGP Logo" width="400">
</p>

The panel half of ThetaGP: an ESP32-S3 that drives the display mounted across
the board. A 156x428 NV3007 sits on its side, so LVGL draws the menu on the
quarter turn of it, 428x156: menu cards on the left, a vertical position
indicator in the middle, and the selected card's summary on the right.
The cards follow a curved path as they scroll; the pages behind them share
the same flat palette.

This firmware is not the gamepad's own and never touches USB HID. The screen it
draws is a view of the main board's state: over one UART it greets the board,
beats what is on screen, and takes the navigation steps the board sends, in the
messages of `ThetaGP.PB`.

## What a build needs

| | |
|---|---|
| ESP-IDF | `6.1.0`, with `IDF_PATH` set — `source ~/.espressif/tools/activate_idf_v6.1.sh` |
| CMake | 3.25 or newer to read the firmware presets (schema version 6); those presets require Ninja |
| `protoc` + python protobuf | the codec of `Link.proto` is generated at configure time; the system Python is preferred, because the ESP-IDF venv has no protobuf |
| the schema | `git submodule update --init lib/ThetaGP.PB` |
| network, first configure only | `lib/CMakeLists.txt` pins and fetches LVGL, nanopb, `esp_lvgl_adapter` and `esp_lcd_touch` into `lib/`; after that the build is offline |
| SDL2 | the simulator only: an existing source tree in `lib/sdl2` takes priority, then a system SDL2; otherwise it is fetched into `lib/sdl2` |

Nothing is vendored and the component manager is off: there is no
`idf_component.yml`, `managed_components/` or `dependencies.lock`. A new
component is a new pin in `lib/CMakeLists.txt`.

## Build the firmware

```sh
source ~/.espressif/tools/activate_idf_v6.1.sh   # IDF_PATH, toolchain, idf.py
git submodule update --init lib/ThetaGP.PB       # once per clone

cmake --preset esp32s3                           # configure → build/esp32s3
cmake --build --preset esp32s3                   # debug

cmake --preset esp32s3-release                   # → build/esp32s3-release
cmake --build --preset esp32s3-release           # what a board should run
```

The presets live in `CMakePresets.json`: `esp32s3` (Debug) and
`esp32s3-release`, each keeping its tree under `build/<preset>/`. CMake
normally reconfigures automatically when a `CMakeLists.txt` or an included
CMake script changes. Re-run the configure explicitly after changing the
protocol schema or its generator: the codec is generated at configure time,
and those inputs are not registered as build dependencies.

`idf.py build` works too (tree in `build/`, `sdkconfig` seeded from
`sdkconfig.defaults`), but the presets are what the repository configures with.

The output is `build/<preset>/ThetaGP.Coprocessor.elf` next to its `.bin`.

`sdkconfig` is generated and gitignored; delete it if a change to
`sdkconfig.defaults` does not take effect.

## Flash and watch

The console is **USB-Serial-JTAG on the board's own USB port** (GPIO19/20), not
the debug probe. The port number moves between flashes, so find it by its name:

```sh
ls -l /dev/serial/by-id/usb-Espressif_USB_JTAG_serial_debug_unit_*-if00
# usb-Espressif_USB_JTAG_serial_debug_unit_E8:F6:0A:84:40:7C-if00 -> ../../ttyACM2
```

```sh
python3 $IDF_PATH/tools/idf.py -B build/esp32s3-release -p /dev/ttyACM2 flash
python3 $IDF_PATH/tools/idf.py -B build/esp32s3-release -p /dev/ttyACM2 monitor
```

A board that came up right says, in this order:

```
[INFO ][nv3007_lcd.cpp:168]: nv3007: io ESP_OK (0), 60000000 Hz asked
[INFO ][lvgl_display.cpp:65]: nv3007: 428x156 ready
[INFO ][nv3007_lcd.cpp:138]: panel: backlight on
[INFO ][link.cpp:80]: link: codec ok
[INFO ][link.cpp:95]: link: loopback ok (7/7 B)
[INFO ][link.cpp:102]: link: uart1 4000000 baud, tx 4 rx 5
[INFO ][link.cpp:112]: link: ready
[INFO ][panel_protocol.cpp:176]: link: board BoringTechH743 0.3.0
```

The `I (…) esp_lvgl:adapter` lines between them are the adapter's own, through
ESP-IDF's logger. Everything this firmware says goes through `utils/log`: a
level, the file and line, and the message. The logger keeps the last 16
messages in memory for callers of `Log::read()`; the firmware does not
currently replay them when a serial monitor connects late.

`link: board …` is the main board answering its greeting: the whole path —
UART, framing, decode, dispatch, the model — is working. The panel driver and
the adapter are on SPI2 at 60 MHz; the link is UART1 at 4 Mbit/s.

## Build and run the simulator

The simulator compiles the real `main/ui/` sources on this machine and draws
into an SDL window instead of the panel. It is the fast way to check a UI
change, and it is what the frame comparison runs on.

It needs Python 3, CMake and a C/C++ compiler with C++20 support. ESP-IDF,
`protoc` and the protocol schema checkout are only needed for the firmware.
Ninja is optional for the simulator; Visual Studio is supported on Windows.
Run these commands from the repository root (`python` may be the Python 3
command on Windows):

```sh
python3 simulate/launch.py                 # configure, build, run
python3 simulate/launch.py --clean         # throw the build tree away first
python3 simulate/launch.py -- --dump simulate/build/frame.ppm  # headless
```

The launcher builds only the `simulate` target, in Release mode, then runs
it. Build `compare`, `frame_test` and `ui_test` separately as shown below.

Keys: `up`/`left` previous, `down`/`right` next, `enter` open, `backspace`
back. Everything after `--` goes to the binary (`--scale F`, `--dump FILE`).

For a specific page or popup, use `--page` and a comma-separated action
sequence. Dumps use a simulated clock, so the animations settle without
waiting for wall-clock time:

```sh
python3 simulate/launch.py -- --page options --dump simulate/build/options.ppm
python3 simulate/launch.py -- --page options --actions next,enter --dump simulate/build/socd.ppm
```

`--page` accepts `home`, `monitor`, `options`, `mapping`, `profiles` and
`about`; `--actions` accepts `next`, `prev`, `enter` and `back`.

To configure and build by hand:

```sh
cmake -S simulate -B simulate/build -DCMAKE_BUILD_TYPE=Release
cmake --build simulate/build --target simulate --config Release --parallel
```

Single-configuration generators such as Ninja use `CMAKE_BUILD_TYPE` and
place the executable directly under `simulate/build/`. On Linux or macOS:

```sh
./simulate/build/simulate
```

With a multi-configuration generator such as Visual Studio, `--config Release`
selects the build configuration and the executable is under `Release/`.
For example, after the build above, run it from PowerShell with:

```powershell
.\simulate\build\Release\simulate.exe --scale 2
```

The simulator never compiles `nv3007_lcd.cpp`, `lvgl_display.cpp`,
`button.cpp` or `link.cpp`: it validates the UI, not the panel driver, the
adapter or the wire.

## Check what a change did

After configuring the simulator, build the verification programs:

```sh
cmake --build simulate/build --target compare frame_test ui_test --config Release --parallel
ctest --test-dir simulate/build -C Release --output-on-failure
```

With a single-configuration generator on Linux or macOS:

```sh
./simulate/build/compare        # one frame hash per step of a fixed script
./simulate/build/frame_test     # the link's framing, on this machine
```

With Visual Studio on Windows, from PowerShell:

```powershell
.\simulate\build\Release\compare.exe
.\simulate\build\Release\frame_test.exe
```

`ui_test` checks shared dialogs, virtualized scrolling, confirmation and
cancellation, protocol-valued settings, sparse profile IDs, full mapping
tables, home-summary data and interrupted navigation through the real pages.
CTest runs it alongside `frame_test` and a bounded `compare` smoke test.

`compare` drives the menu through a fixed script on a fake clock — the home
cards, a move interrupted by a move, the profile level's names, menu, window
and values, model updates — and prints one hash a frame. Two builds of the same
program that print the same lines draw the same picture, which is how a
refactor is shown not to change the panel. To compare against another commit,
`git worktree add` it, build the same target there, and `diff` the two outputs.

## UI components

Home keeps the curved menu and position rail, with one full-width headline
and three subdued facts for each entry. Monitor reads board telemetry and
shows unknown values while disconnected; Options and Mapping explicitly
summarize the current profile's local preview. Mapping counts assigned inputs,
independently of the table's capacity. Profiles separates the active ID,
stored total and read-only Default; About distinguishes panel firmware, main-board
firmware, chip and display. Long headlines fall back to smaller type and
ellipsis. Rapid navigation targets the latest selection immediately, even
before its spring finishes.

Secondary pages share `ui/widgets/page_frame` for their header and content
area. Pages and dialogs do not show bottom navigation hints.
`ui/widgets/dialog` presents copied row specifications,
numeric adjustments or confirmations; it owns the cursor and scrolling.
Its 304x112 window is centred in its parent (80% of the original 380x140).
List rows and titles use 12px type, distinct from the larger secondary-page
text; numeric editors use 14px type. Secondary-page parameter rows are
borderless, with names and values vertically centred in their rows.
Callers read the selected stable ID or numeric value and handle acceptance
and cancellation. The cursor and the checked current value are independent.
List dialogs use a thin vertical position bar instead of a numeric `x/n`
counter; the thumb follows the cursor from the first to the last option.
Empty and single-option lists have no position bar.

Mapping uses the spring-scrolling `ui/widgets/selector`: source slots are
shown as `BTN0` onward, separate from the target names. The supplied physical
input count limits the selector (up to 32); an unknown count shows a waiting
state. Only five rows are instantiated, even for a 32-input board. Destinations
use the protocol's 32 GamepadButton values plus `Unmapped` (255). Editing one
input preserves every other entry in the full 32-element table.
`ui/widgets/indexed_label` keeps the word and number on one baseline without
an inserted space: a smaller neutral prefix and a larger, accented index.
The focused input stays centred; navigation stops at either end. Confirm
opens the shared target dialog. Profile mapping popups use the same source
labels and target editor.
Focus uses surface fill and text contrast, not orange outlines. The active
profile is distinguished by its name colour independently of cursor focus.
Profile menu field names are uppercase, submenu entries use only a chevron,
and the profile page has no browse/preview header caption.

`ui/settings` uses these components for both the Options page and profile
popups. Options carries USB input mode, the five SOCD modes, four-way mode,
read-only report rate, log level and press/release debounce counts. USB mode
uses the sparse protocol values and marks HID fallback modes, the unsupported
keyboard entry, configuration-only mode and the restart requirement. RGB STRIP
has its own profile popup: effect, brightness (raw 0-128, with a percentage for
display), hue (0-360), saturation (0-255), and refresh rate (1-100 Hz).

Drafts are held by profile ID (0-15) during the current run; they are not
persisted or sent to the main board yet. Default is read-only. Profile entries
use explicit IDs and names, not a sequence reconstructed from the reported
count; until that list arrives, only the active profile is shown. The simulator
provides an explicit fixture (four inputs, sparse profiles and a complete
mapping table). Production firmware does not use that fixture.

Profiles ends with `+ NEW PROFILE`: choose an existing profile to copy, then
confirm the generated name (`Profile 1`, `Profile 2`, ...; these are names, not
reserved IDs). Creating does not activate the copy. To switch, open a profile,
select `ACTIVATE` and confirm; the current profile instead shows `ACTIVE`.
Default cannot be edited but can be activated or used as a copy source.
Confirmation shows CANCEL and CONFIRM side by side; direction keys move the
focus, defaulting to CANCEL. Back before submission cancels; Back after
submission dismisses the window without pretending to cancel the operation.

`ui/profile/profile_actions` queues one intent at a time, with a token and a
three-second timeout. Submission changes no profile list or active marker.
A matching success and an authoritative list publish IDs, names, count and
active selection together. Failure, disconnection and timeout show no false
success; an uncertain outcome requires a fresh list before another attempt.
The simulator supplies delayed acknowledgements through
`simulate/profile_simulator`; its copies are local preview fixtures and last
only for the current process. The Profiles header and action windows explicitly
say `Simulator`. Firmware leaves the backend unavailable until it is wired.

CDC and UART are distinct: Toolkit uses CDC; UART exchanges Coprocessor
messages only (navigation to the panel, configuration operations back to the
main board and their replies). Common configuration semantics do not make
UART a Toolkit endpoint. The current Link.proto path handles identity, state,
navigation and heartbeat only. The profile intent/reply seam is ready, but
encoding these operations as Coprocessor messages and handling their replies
is not implemented here. No ThetaGP firmware is modified for the UI work.

## Where things are

```
main/
  main.cpp            app_main, only calls Coprocessor
  app/                boot order, the protocol loop, the board button
  wire/               frame (framing + a queue of whole frames), dispatch
                      (read one payload, route it into an inbox)
  protocol/           Link.proto session: hello, beat, apply; the transport and
                      panel seams the app fills in
  ui/                 model, menu, splash, theme, spring, pages/, profile/,
                      widgets/, assets/
  utils/log/          the logger: levels, a threshold, and the last lines kept
  drivers/            display/ (esp_lcd panel, its sequence, the adapter),
                      input/ (the board button), link/ (the UART and its task)
```

Dependencies only point down: `app → protocol → wire`, `app → protocol → ui`,
and `app → drivers`. `ui/` includes neither `protocol/` nor `drivers/`, and
neither `protocol/` nor `wire/` names a driver — the app hands the session the
wire and the panel at `init`.

Both cores are used: the LVGL task on core 0 with the app loop, the link task
reading its UART on core 1, and the frame queue as the only thing between them
— one producer, one consumer, each index written by one task, so it needs no
lock. `AGENTS.md` has the invariants that keep it that way, and
`docs/restructure-plan.md` (a local note, not tracked) records how the tree got
here and why the two cores are split this way.

## Licence

GPLv3. `main/pb/` is generated from `ThetaGP.PB` and is not tracked.
