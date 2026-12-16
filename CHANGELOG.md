# Changelog

All notable changes to UartX are recorded here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and the project uses
[Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [1.5.0] - 2026-12-16

### Added

- **Macros.** Create them with the ribbon's **Macros...** button (or *Settings ›
  Macros*); each appears as a small button in a thin bar just above the Send
  box and sends its command with one click. Saved with configurations.
- **Release Claude.** A button in the Claude tab (and *Tools › Release Claude*)
  disconnects the AI agent without closing UartX. The agent is told it was
  released and `uartx-ctl launch` will not take over again unless asked
  (`--again`).
- **Claude activity** in the ribbon and the Tools menu brings the Claude tab
  back after it was closed.
- Closing UartX after changing color rules, filters or macros asks whether to
  save them to the loaded configuration or under a new name. Only changing
  the port or baud rate does not ask.

### Changed

- **Logs are one plain file again**, as in 1.3: exactly the bytes received,
  named by the file-name template, appended to or replaced as chosen. No
  session folders, no `lines.log`, and nothing is deleted automatically.
- **Claude's activity is never saved automatically.** *Save activity...* in
  the Claude tab writes it to a file you choose.
- **One tab for everything Claude does**: when it connected, each request with
  the lines it was sent, its findings and its live views.
- The ribbon group is now **Tools** (Color rules, Filter window, Macros,
  Claude activity).

### Fixed

- Split screen: the window can be snapped to half the screen with a filter
  view open. The ribbon scrolls instead of holding the window wide, and in a
  narrow window the side panel steps aside so the log keeps the full width.

## [1.4.0] - 2026-11-17

### Added — Claude Code integration (Windows only)

- **Claude Code can watch a UART session without reading the whole log.**
  `uartx-ctl` asks a running UartX for exactly the lines it needs: a summary
  that returns counts only, searches with context, the newest lines, or a wait
  for the next matching line. UartX does the filtering and replies with a
  capped excerpt of up to 200 lines.
- **What Claude did is shown to the user.** A *Claude — findings* tab lists
  Claude's findings in plain words with line numbers, every request with the
  reason Claude gave for it, and the exact lines each request returned. *Save
  report...* writes all of it to Markdown, and `claude-report.md` is saved in
  the session folder when the session ends.
- **AI views**: Claude can open filtered views, labelled *AI ·*, in the side
  panel to show a pattern such as connection attempts, errors or memory dips.
- **Claude-only control.** The features are active only when Claude starts
  UartX (`uartx-ctl launch`) or visibly takes over an open one. A UartX
  started by the user stays a plain logger. Claude can read the device's
  output but cannot send anything to it.
- The Windows installer can add `uartx-ctl` to PATH and install the UartX
  skill for Claude Code. The connection is a per-user local named pipe and
  never touches the network.
- **Side panel for filter views**: views open as tabs beside the terminal at a
  quarter of the window width. Drag the divider to resize, or pop a view out.

### Changed

- **Reading, logging and matching moved off the window's thread.** Each
  connection now has its own pipeline thread that frames the bytes into lines,
  decodes them, matches colour rules and writes the log; the window only draws
  what it is handed every 40 ms. If the device outruns the screen, the terminal
  shows `… N lines not displayed (all saved to log) …` instead of falling
  behind, and the log still records every line.
- **Logs are now a folder per session**: `raw.log` (exact bytes),
  `lines.log` (numbered, timestamped records, including what you sent and
  connect/disconnect events), `lines.idx` (index) and `session.json`.
  `lines.log` rolls over to `lines.2.log` at 256 MB.
- **`raw.log` is byte-exact.** Until 1.3 every line ending in the log was
  rewritten as LF. Line endings are now kept as the device sent them.
- The log-name template now names the session folder; the *Append* option is
  gone, since every session has a folder of its own.
- Colour rules and filters match the decoded text with ANSI escape sequences
  removed, so a rule for `ERROR` also matches a device that colours the word.
- Text you send is encoded with the session's encoding (UTF-8 by default)
  instead of Latin-1, so characters outside Latin-1 are no longer sent as `?`.

### Added

- **Log retention**: keep logs for 1 hour to forever (default 12 hours) and up
  to a size cap (default 1 GB). Cleanup runs at startup and hourly, oldest
  first, never touches the open session or anything UartX did not create, and
  warns instead of deleting when the open session alone exceeds the cap.
- **Line framing** options: custom terminator, idle gap (binary protocols),
  fixed length, or none, beside the default CR/LF handling. Lines without a
  terminator are cut at 4 KB.
- **Text encoding** options: Auto (UTF-8, with any other byte shown as
  `‹xNN›`), UTF-8, Latin-1, Windows-1252, and legacy codecs where the Qt build
  supports them.
- **Escaped** display mode, spelling out control bytes (`\r`, `\x1b`).
- The status bar shows the line count and the log retention policy; a log
  that stops writing (disk full, folder gone) is reported in red and the
  session carries on.
- Automated tests (Qt Test, run by CI on all three platforms) for framing,
  decoding, the log store, retention and a 200,000-line pipeline stress test.

### Fixed

- A line shown early because the device paused mid-line was never delivered
  to filter windows, and its remainder was matched as a separate line. Filter
  windows now receive such a line once, complete.

## [1.3.0] - 2026-10-13

### Added

- **macOS support.** UartX now runs on every Mac with macOS 12 Monterey or
  newer, as one universal app that is native on both Intel and Apple Silicon.
  It ships as `UartX-<version>-macos.dmg`: open it and drag UartX onto
  Applications. The app carries its own Qt, so nothing else needs installing.
  - Serial ports are found under `/dev/cu.*`: `cu.usbserial-…`,
    `cu.usbmodem…`, `cu.SLAB_USBtoUART`, `cu.wchusbserial…` and the like. The
    `tty.*` twins, which wait for a carrier signal USB adapters never raise,
    are left out, and so is the built-in `Bluetooth-Incoming-Port`.
  - Non-standard baud rates (460800, 921600, 1500000, 2000000, …) work through
    the macOS `IOSSIOSPEED` call, as they do on Linux through `termios2`.
  - Shortcuts are shown the Mac way in the About box and tooltips (⌘R, ⌘F, ⌘L,
    ⌘C). The Control key stays free, so Control+C in the terminal reaches the
    device as 0x03, as it does in Terminal.app.
  - The Release workflow builds, checks and attaches the `.dmg` and
    `SHA256SUMS-macos.txt` alongside the Windows and Linux packages, and CI
    builds macOS on every push.
- `scripts/build_macos.sh` builds the app, and with `-p dmg` the disk image, in
  one step.

### Fixed

- **A port another program already had open could be opened a second time**
  on drivers that ignore `TIOCEXCL`. UartX now also takes the advisory lock
  that screen, minicom and pyserial use, and says the port is in use instead of
  silently sharing it.
- **Mark and space parity on a system without them** now fail with a message
  that names the setting. Before, the Linux flag value was applied blindly.
- **The Filter view's "No text filters yet" hint** grew a horizontal scroll bar
  when the docked pane was narrow. The hint now wraps to the width it has.

## [1.2.0] - 2026-10-05

### Added

- **Filter views dock beside the terminal.** A new filter view opens in a
  split pane to the right of the stream rather than as a separate window that
  hides behind the main one the moment it loses focus. **Pop out** moves it to
  its own window for a second monitor, **Dock** brings it back, and the divider
  sets the balance.
- **The dock holds one view at a time.** The first filter view opens beside the
  terminal; every one after it opens as a window of its own, which is where a
  second or third view wants to be anyway -- on another monitor, or overlapping
  the stream while you read it. Stacking them all into the splitter divided the
  width again with each new view until none of them was wide enough to hold a
  log line, and squeezed out the terminal they were meant to be read against.
  **Dock** on a floating view still works and pops out whichever view is in the
  dock, so the split pane always shows the one view you chose for it.
- **The colours the device sends are obeyed.** Firmware that colour-codes its
  own output with ANSI escapes is shown in those colours. A matching colour
  rule still wins on the lines it claims, because a rule is the user stating
  what matters and that outranks the firmware's opinion. The palette is muted
  to sit on the terminal's near-black background rather than using the raw VT
  primaries, and it can be switched off under *Settings > Terminal*.
- The window opens maximised, so a session starts with the whole log visible.
- **The logo is shown while the window is built.** A fixed 192 pt mark, held for
  the short moment startup takes, so launching UartX acknowledges the click
  instead of leaving an empty desktop until a full-screen window appears out of
  nowhere. Whatever the window build already consumed counts towards that
  interval, so a slow machine waits less rather than more, and a click
  dismisses it.

### Changed

- **The ribbon fills the width of the window.** Spare width is shared between
  the group boxes instead of pooling into one dead gap at the right-hand end.
  The 12px spacing between groups is unchanged, so the grouping reads the same
  at any size.
- **The ribbon's collapse control is a real button** carrying the same chevron
  the combo boxes use, rather than the platform style's small filled triangle,
  which matched nothing else on screen.
- **The window title is shorter**: *UartX - UART debugging & log analysis*. A
  title bar is read at a glance and competes for width with every other window
  on the taskbar, so it should name the tool and what it does and stop there.
  Who the tool is for is positioning, which belongs in the README and not in
  the chrome of every window and every taskbar button. The same line is the
  subtitle of the About box and the one-line description the Linux desktop
  entry and the packages carry.

### Fixed

- **The port box went on showing a port that was no longer there.** When the
  scan found nothing, the previous session's port was left sitting in the box,
  where an unplugged `COM5` looked exactly like a present one -- and pressing
  **Connect** then failed on a port the machine had never offered. With nothing
  detected the box is now cleared and reads *No ports found*, the tooltip says
  to plug a device in and press **Refresh**, and loading a saved configuration
  cannot put a dead port back. A port the scan does not know can still be typed
  in, exactly as before.

## [1.1.2] - 2026-09-28

### Changed

- **New logo, applied everywhere.** The app icon, the About box and the README
  header now come from one pair of masters in `resources/logo/`, and
  `scripts/make_icon.py` derives every size and ink from them — change the
  masters, re-run the script, and nothing else needs editing.
- The **app icon** is white artwork on a dark rounded plate. It is the one
  asset that cannot adapt to its surroundings: it lands on a taskbar or
  launcher that may be light or dark, and a single-ink transparent logo
  disappears against one of them. Everywhere the background *is* known — the
  About box, the README — the logo stays transparent and is re-inked to suit.

### Fixed

- **Firmware that colours its own output was displayed as garbage.** A device
  emitting ANSI escape sequences (`ESC[31m` and friends) had them rendered as
  literal `[31m` noise around every line, because the ASCII view passed the
  line to the widget untouched — UartX is a log viewer, not a terminal
  emulator, so it never interpreted them. Escape sequences and stray control
  bytes are now removed from the ASCII view. The HEX views still show every
  byte, and colour rules still match the raw text, so nothing about filtering
  changes.
- **The session log was not the raw bytes, despite promising to be.** Every
  byte below 0x20 or at/above 0x7F was replaced with `.` before writing, so
  escape sequences, UTF-8 and binary payloads were destroyed in the capture —
  while the display, which is where cleaning belonged, got the raw line. The
  two were exactly inverted. The log is now written byte for byte, using a
  latin-1 round trip so bytes above 0x7F are not re-encoded.
- **The session log no longer starts with a header line.** A banner naming the
  date, port and baud was the one thing in the file the device had not sent,
  which broke the "exactly what came off the wire" guarantee and anything that
  parses or diffs a capture. The file name already carries the date and port,
  and a Filter window's **Save output** remains the place for a header that
  describes how a view was produced.

## [1.1.1] - 2026-09-19

### Fixed

- **The Windows packages would not start on a machine without MinGW
  installed**, failing with a "DLL not found" box naming
  `libgcc_s_seh-1.dll`. The executable imports the MinGW runtime directly, and
  `windeployqt` only copies it when it can find the toolchain on `PATH` —
  which is true of `scripts/build_release.bat` and was not true on CI. So every
  local build worked and every published build was broken. CMake now installs
  the runtime explicitly, resolved from the compiler itself rather than from
  `PATH`, and the release workflow fails if anything the staged binaries import
  is neither shipped nor a Windows system DLL.

- **No AppImage was ever published.** `make-appimage.sh` cd's into the build
  directory partway through, so a build directory passed as a relative path --
  which is how the release workflow called it -- stopped resolving, and
  linuxdeploy inspected a directory that did not exist. It reported "Could not
  find Qt modules to deploy" and the script went on to print an empty "written
  to:" line and exit successfully. Calling it through `build_release.sh`, which
  passes an absolute path, always worked. The path is now resolved before
  anything else, and the script fails if no image was produced.

- **A new Filter window showed every line while all of its sources sat
  unticked.** Nothing ticked was treated as "no filtering" rather than "nothing
  chosen", so the checkboxes and the contents disagreed from the moment the
  window opened. A window now starts with every colour rule already ticked, and
  unticking everything shows nothing — what is ticked is what you see. A user
  with no colour rules and no text filters at all still gets the full stream,
  since there is nothing to choose from.

### Added

- Screenshots in the README, and the wordmark at the top of it in both inks so
  it follows the reader's light or dark theme.
- A "Which file do I need?" table in the README, mapping each release asset
  to the platform it is for, since the Releases page keeps its Assets list
  collapsed and offers the source archives alongside the real downloads.

## [1.1.0] - 2026-09-11

Linux support, and the three bugs found while testing it.

### Added

- **Linux support.** The POSIX serial backend (`termios` / `select`, with
  `/sys/class/tty` port enumeration) sits behind the same Qt-free interface as
  the Win32 one, so everything above it is shared unmodified.
- Linux packages: `.deb`, `.rpm`, `.tar.gz` and a self-contained AppImage that
  bundles Qt and needs no root. The `.deb` and `.rpm` install a desktop entry
  and the icon theme files, so UartX appears in the applications menu.
- `scripts/build_release.sh` builds and packages in one step, and warns when
  the Qt it found is not the distribution's — which would produce a `.deb`
  that installs nowhere else.
- Both CI and the release workflow now build Linux alongside Windows.

### Fixed

- **Session logs were never written on Linux.** The `&H` placeholder in the log
  file name was substituted with the raw port, and a POSIX port is a path
  (`/dev/ttyUSB0`), which turned the file name into a path through directories
  that do not exist. The port is now reduced to a filename-safe token, and the
  parent directory is created as a backstop. Windows was unaffected, because
  `COM5` contains no separators.
- **Crash when disconnecting.** Every teardown ignored what `QThread::wait()`
  returned and destroyed the thread anyway; a timeout meant destroying a thread
  still inside `run()`, which aborts the process. Teardown now goes through one
  place that only deletes the worker once it has actually finished, and
  otherwise lets it delete itself on `finished`.
- **A write to an unresponsive device could hang the reader thread.** The POSIX
  backend wrote to a blocking descriptor, so a device asserting flow control —
  or unplugged mid-write — parked the thread indefinitely and made the teardown
  above time out. Writes now wait for writability with a deadline.
- **Dialogs were unreadable: light-grey text on a light background.** The
  stylesheet gave `QMainWindow` a dark background but never named `QDialog`, so
  every dialog kept the platform's own light window colour while the `QLabel`
  rule painted light-grey text onto it — measured at a 1.24:1 contrast ratio.
  Dialogs and the widgets they are built from are now styled explicitly, and a
  dark `QPalette` is applied so anything the stylesheet does not name still
  gets the right colours. The same dialog now measures 12.93:1. This affected
  both platforms; it was simply more obvious against a Linux desktop theme.
- **UartX would not start on a Wayland session** without `qt6-wayland`
  installed, which is the default state on WSLg and on a fresh Wayland desktop:
  Qt aborted with "Could not find the Qt platform plugin wayland" instead of
  falling back. It now asks Qt for `wayland;xcb` so a missing plugin degrades
  to X11, and the `.deb` recommends `qt6-wayland`.

## [1.0.0] - 2026-09-09

First public release. Windows only.

A UART debugging and log analysis tool for embedded and firmware developers:
you filter the view, never the data, so a busy log becomes readable without
removing prints from the firmware.

### Added

- **Colour rules** — each a name, a keyword and a colour. Any line containing
  the keyword is shown entirely in that colour. Rules are evaluated in order,
  first match wins, and can be reordered, disabled or made case-sensitive.
  Nothing about the device's log format is assumed; the four starter rules are
  defaults a user can delete.
- **Filter windows** showing only selected lines, chosen by colour rule or by
  text filter, with search over captured lines and savable output carrying a
  header of the settings that produced it. Several windows can watch different
  subsets side by side, each following the live stream independently, while the
  full stream keeps being recorded.
- **Serial terminal** with live port enumeration and configurable baud rate,
  data bits, parity, stop bits and flow control. Auto-reconnects when the
  device reboots or the USB-serial adapter blips.
- **Collapsible ribbon** for the controls needed during normal debugging, with
  optional aids kept out of the way under *Settings*.
- **Send box with persistent history**, a selectable line ending, and optional
  local echo.
- **Optional display aids** — millisecond timestamps, RX/TX indicators and
  ASCII / HEX / HEX + ASCII modes. All off by default and display-only: the
  session log and the rule matching always see the raw text.
- **Optional session logging** that records the bytes the device sent and
  nothing else — no timestamps, direction markers, hex formatting or colours.
- **Persistent configuration** in a single `config.json`, plus named
  configuration snapshots.
- **CR/LF normalisation** — LF, CRLF, bare CR and LFCR all render as exactly
  one line break, including when a terminator is split across read chunks.
- **Windows installer and portable zip**, both carrying their own Qt runtime so
  the target machine needs no Qt installation. The installer runs without
  administrator rights and leaves `config.json` alone on uninstall.

[Unreleased]: https://github.com/Shamanthpoojary/UartX/compare/v1.5.0...HEAD
[1.5.0]: https://github.com/Shamanthpoojary/UartX/compare/v1.4.0...v1.5.0
[1.4.0]: https://github.com/Shamanthpoojary/UartX/compare/v1.3.0...v1.4.0
[1.3.0]: https://github.com/Shamanthpoojary/UartX/compare/v1.2.0...v1.3.0
[1.2.0]: https://github.com/Shamanthpoojary/UartX/compare/v1.1.2...v1.2.0
[1.1.2]: https://github.com/Shamanthpoojary/UartX/compare/v1.1.1...v1.1.2
[1.1.1]: https://github.com/Shamanthpoojary/UartX/compare/v1.1.0...v1.1.1
[1.1.0]: https://github.com/Shamanthpoojary/UartX/compare/v1.0.0...v1.1.0
[1.0.0]: https://github.com/Shamanthpoojary/UartX/releases/tag/v1.0.0
