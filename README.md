<!-- The wordmark is a single-ink mask, so it ships in both inks and follows the
     reader's theme -- the same thing the About box does at run time. -->
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/Images/wordmark-dark.png">
  <img src="docs/Images/wordmark-light.png" alt="UartX" width="96">
</picture>

**Turn thousands of lines of firmware output into the information you actually need.**

[![Release](https://img.shields.io/github/v/release/Shamanthpoojary/UartX?sort=semver)](https://github.com/Shamanthpoojary/UartX/releases/latest)
[![CI](https://github.com/Shamanthpoojary/UartX/actions/workflows/ci.yml/badge.svg)](https://github.com/Shamanthpoojary/UartX/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
![Platform: Windows, macOS and Linux](https://img.shields.io/badge/platform-Windows%20%7C%20macOS%20%7C%20Linux-lightgrey)

UartX is a UART-based debugging and analysis tool built specifically for
embedded and firmware developers.

> **Made with Claude Code.** UartX was developed entirely using
> [Claude Code](https://claude.com/claude-code), Anthropic's AI coding assistant.
> I'm saying this up front because I want to be open about how it was made.

### **[⬇ Download the latest release](https://github.com/Shamanthpoojary/UartX/releases/latest)** &nbsp;·&nbsp; [which file do I need?](#which-file-do-i-need)

> **New in 1.4 — debug with Claude Code (Windows only).** Claude asks UartX for
> just the lines it needs, and UartX shows you, in plain words, what Claude
> looked at and what it found. [See how it works ↓](#debug-with-claude-code-windows-only)

## Sound familiar?

Your board is printing at 115200 baud. Six tasks, all logging, all interleaved.
Somewhere in that wall of text a sensor read is failing — once every few
minutes, never in the same place twice. You need to see the failure *and* what
the other tasks were doing when it happened.

So you scroll. Then you stop scrolling and start deleting: comment out the
chatty task's prints, drop the log level, rebuild, reflash. Now the output is
readable — and the bug has moved, because you changed the timing. Or it stopped
reproducing. Or it is still there, but you removed the one line that would have
explained it.

**That is the trade UartX removes.**

Leave every print in the firmware. Define a rule for what you are hunting, open
a Filter window, and watch only those lines — live, in their own window — while
the complete unfiltered stream keeps being written to disk exactly as the device
sent it.

You filter the view, never the data. When you finally catch the failure, the
full log is still sitting there with all the context you did not think you would
need.

![The UartX main window: live UART traffic with user-defined colour rules applied](docs/Images/Main_window.png)

*The full stream, coloured by your own rules. Nothing is hidden here — this is
everything the device sent.*

## How it works

**1. Say what matters.** A colour rule is a name, a keyword your firmware
actually prints, and a colour. `|E|` in red. `TASK6` in amber. Nothing is built
in — UartX assumes nothing about your log format, so the rules are whatever your
firmware happens to emit.

![The Color rules window: each rule is a name, a keyword and a colour](docs/Images/Color_window.png)

*Rules are yours. Reorder them — first match wins — switch one off without
deleting it, or make a keyword case-sensitive.*

**2. Open a window on it.** Tick that rule in a Filter window and you see only
the lines it matches. Open several windows to watch different subsets side by
side — one for faults, one for a single task, one for a state machine — each
following the live stream independently.

![A Filter window showing only the lines matching the ticked colour rules](docs/Images/Filter_window.png)

*The same session, narrowed to what you are hunting. Search back through what a
window has already collected, and save just those lines to their own file.*

**3. The full log keeps recording.** The session log holds the raw bytes the
device sent and nothing else: no timestamps, no direction markers, no hex
formatting, no colours. Filters, highlighting and display options never touch
it. What lands on disk is what came off the wire.

## Debug with Claude Code (Windows only)

> **The AI features are available on Windows only.** The 1.4 Windows installer
> adds them. The macOS and Linux packages give you everything else on this page,
> without the Claude integration.

A UART log can run to thousands of lines. Pasting it into an AI is slow, costly,
and hides the one line that matters under everything else. And if the AI then
tells you "the network is failing", how do you check that without reading the
log yourself?

UartX solves both. **Claude Code never reads the log.** It tells UartX what it is
looking for, and UartX filters the live stream itself and sends back only the
matching lines, capped and numbered. Everything Claude asked, every line it
was sent, and everything it concluded is shown to you inside UartX, in plain
language.

### Claude only gets the lines it asks for

![Claude Code asking UartX for specific lines with uartx-ctl](docs/Images/AI/08-claude-code-commands.png)

*What Claude Code runs. A summary returns counts only, with no log text. A
search returns just the matching lines. Each request says **why** it is being
made, and you see that reason in UartX too.*

In the session shown here, the board printed 196 lines and Claude was sent
about 30 of them. UartX keeps the full log on disk the whole time, byte for
byte, so nothing is lost by asking narrowly.

### You can see what Claude found, and check it

![The Claude tab in UartX: findings, every request, and the exact lines sent](docs/Images/AI/01-claude-findings.png)

*The **Claude** tab beside the live terminal. **Findings** explain the log in
plain words, with line numbers (#30, #34…) you can check. **What Claude looked
at** lists every request in order, with its reason.*

![Selecting a request shows exactly which lines Claude received](docs/Images/AI/07-claude-evidence-broken-lines.png)

*Click any request and the bottom pane shows the exact lines Claude was sent
for it, so you can see what each conclusion was based on. Here, lines #18–#19
show two firmware tasks printing over each other.*

When the session ends, all of this is saved as `claude-report.md` in the
session's log folder, so you can read it later or attach it to a bug report.

### Views that turn a pattern into a short list

Claude can open filtered views in UartX to make a pattern visible. Each view
is labelled **AI**, says which lines it matches, and keeps following the live
stream. The views share the side panel, which starts at a quarter of the
window; drag the divider to resize it, or pop a view out into its own window.

| | |
| --- | --- |
| ![AI view: network connection attempts](docs/Images/AI/02-ai-view-network.png) | ![AI view: every error and warning](docs/Images/AI/03-ai-view-errors-warnings.png) |
| **Network:** fails, fails, connects, every cycle. In a scrolling terminal this repeats once every 20 seconds and is easy to miss. | **Errors and warnings:** every one in one place, pulled out of the live stream. |
| ![AI view: memory dips and recoveries](docs/Images/AI/04-ai-view-memory.png) | ![AI view: lines printed over each other](docs/Images/AI/05-ai-view-broken-lines.png) |
| **Memory:** free heap drops to 38 KiB and comes back. A dip, not a leak. | **Broken lines:** two tasks printing at once. This is a logging bug, not corrupted data. |

![AI view: boot steps with timing](docs/Images/AI/06-ai-view-boot-steps.png)

*Boot steps: the start-up sequence and how long it takes, at a glance.*

### You stay in control

- **Claude's features are off unless Claude opens UartX.** If you start UartX
  yourself, it is a plain UART logger: no Claude tab, and Claude's requests
  are refused.
- When Claude starts UartX (`uartx-ctl launch`), the title bar reads
  *"UartX - under Claude's control"*. If you already have UartX open, Claude
  takes over that window, and the change is shown to you.
- Claude reaches UartX only through a local pipe on your own PC that only your
  user account can open. Nothing is sent over the network.
- Claude reads the device's output but sends it nothing. There is no way for it
  to type into your board.

### Setting it up

1. Install UartX with `UartX-1.4.0-setup.exe` and keep both options under
   *AI agent support* ticked: **Add uartx-ctl to PATH** and **Install the
   UartX skill for Claude Code**.
2. Connect your board, open Claude Code, and ask in your own words, for
   example *"COM7 at 921600: watch the boot and tell me what's wrong."*
   The skill tells Claude how to drive UartX. You don't need to learn any
   commands.

Command reference: run `uartx-ctl --help`, or see
[docs/USAGE.md](docs/USAGE.md#8-debug-with-claude-code-windows).

## Install

Everything comes from one place:

**→ [github.com/Shamanthpoojary/UartX/releases/latest](https://github.com/Shamanthpoojary/UartX/releases/latest)**

> On that page the files are under **Assets**, which GitHub keeps collapsed —
> click it to expand the list. Ignore *Source code (zip/tar.gz)*: those are
> automatic and are not the application.

### Which file do I need?

| You are on | Take this | Then |
| --- | --- | --- |
| **Windows** — normal install | `UartX-<version>-setup.exe` | Run it. Installs per-user, no admin needed. Includes the [Claude Code integration](#debug-with-claude-code-windows-only). |
| **Windows** — nothing installed | `UartX-<version>-portable-win64.zip` | Unzip anywhere, run `UartX.exe`. |
| **macOS** — Intel or Apple Silicon | `UartX-<version>-macos.dmg` | Open it, drag **UartX** onto **Applications**. |
| **Linux** — any distribution | `UartX-<version>-x86_64.AppImage` | `chmod +x`, then run it. Bundles Qt, needs no root. |
| **Linux** — Debian / Ubuntu / Mint / Raspberry Pi OS | `uartx_<version>_amd64.deb` | `sudo apt install ./uartx_*.deb` |
| Verifying a download | `SHA256SUMS-windows.txt` / `SHA256SUMS-macos.txt` / `SHA256SUMS-linux.txt` | See [Verifying a download](#verifying-a-download). |

Everything else in Assets is either a checksum file or the plain tarball under
[Other downloads](#other-downloads).

Nothing needs installing first — each package carries its own Qt runtime or
uses your distribution's.

### Windows

| Download | Use it when |
| --- | --- |
| `UartX-<version>-setup.exe` | Normal install. Start Menu entry, optional desktop shortcut, proper uninstaller. No administrator rights required. |
| `UartX-<version>-portable-win64.zip` | You would rather not install anything. Unzip and run `UartX.exe`. |

Both carry their own Qt runtime. Both also contain `uartx-ctl.exe`, the
command Claude Code uses to talk to UartX. Only the setup file adds it to PATH
and installs the Claude Code skill, so use the setup file if you want the
[AI features](#debug-with-claude-code-windows-only).

> **SmartScreen warning.** The installer is not code-signed, so Windows shows
> "Windows protected your PC" the first time it runs on a machine.
> Choose **More info → Run anyway**. See
> [docs/BUILDING.md](docs/BUILDING.md#code-signing) for why, and what signing
> would take.

> **No COM ports listed?** That is almost always the USB-serial adapter's driver
> rather than UartX. Check **Device Manager → Ports (COM & LPT)**. CP210x and
> FTDI adapters usually install themselves over Windows Update; CH340/CH341
> clones normally need their driver installed by hand.

### macOS

**`UartX-<version>-macos.dmg`** — one universal app that runs natively on both
Intel and Apple Silicon (M1/M2/M3/M4) Macs, on **macOS 12 Monterey or newer**.
It carries its own Qt runtime.

1. Open the `.dmg`.
2. Drag **UartX** onto the **Applications** shortcut beside it.
3. Eject the disk image and start UartX from Launchpad, Spotlight or
   *Applications*.

> **"UartX can't be opened" / "Apple could not verify…" on first launch.** The
> app is not notarized by Apple, so Gatekeeper stops it the first time.
> Choose **Done**, then open **System Settings → Privacy & Security**, scroll
> down to *"UartX was blocked…"* and click **Open Anyway**. (On macOS 14 and
> older, right-click UartX in Applications → **Open** → **Open** also works.)
> You only do this once. From Terminal, the equivalent is:
>
> ```bash
> xattr -dr com.apple.quarantine /Applications/UartX.app
> ```

> **Which port is my board?** Ports are listed as `cu.usbserial-…`,
> `cu.usbmodem…`, `cu.SLAB_USBtoUART`, `cu.wchusbserial…` and so on. FTDI,
> CP210x and CDC-ACM (Arduino, ST-Link, ESP32-S2/S3/C3 USB) adapters work with
> the drivers built into macOS. Older CH340/CH341 boards may need
> [WCH's driver](https://www.wch-ic.com/downloads/CH34XSER_MAC_ZIP.html);
> after installing it, allow it under **System Settings → Privacy & Security**.
> No group membership or `sudo` is needed.

> **Serial settings on macOS.** Everything works as on Linux, including
> non-standard baud rates such as 460800, 921600, 1500000 and 2000000 (when
> the adapter's driver supports them). *Mark* and *Space* parity and 1.5 stop
> bits have no macOS API and are refused with a clear message.

### Linux

**Recommended — `UartX-<version>-x86_64.AppImage`**

**AppImage — portable Linux package:**

```bash
cd ~/Downloads
chmod +x UartX-1.3.0-x86_64.AppImage
./UartX-1.3.0-x86_64.AppImage
```

**Debian, Ubuntu, Mint, Raspberry Pi OS — `uartx_<version>_amd64.deb`**

A proper package: menu entry, icon, and your distribution's Qt rather than a
bundled copy.

```bash
cp uartx_1.3.0_amd64.deb /tmp/
sudo apt install /tmp/uartx_1.3.0_amd64.deb
```

Then launch **UartX** from the applications menu, or run `UartX` (capital U
and X).

> **On Ubuntu 24.04 and newer, use the AppImage instead.** Those releases
> renamed the Qt packages (`libqt6core6` became `libqt6core6t64`), so a `.deb`
> built on 22.04 cannot satisfy its dependencies there.

#### Before your first connection

Serial devices belong to a group your user is not in, so the first attempt
fails with "permission denied". Once, on any distribution:

```bash
sudo usermod -a -G dialout $USER   # Debian, Ubuntu, Raspberry Pi OS
sudo usermod -a -G uucp    $USER   # Arch, Fedora, openSUSE
```

**Log out and back in** for it to take effect. UartX shows this hint in the
error dialog if you hit it.

#### Other downloads

- `uartx-<version>-Linux.tar.gz` — the installed tree, to unpack wherever you
  like.

<details>
<summary>Troubleshooting</summary>

- **`.deb`: "Download is performed unsandboxed as root…"** — harmless, but
  avoid it by copying the file to `/tmp` before installing, as above. apt drops
  privileges to the `_apt` user and cannot read inside your home directory.
- **AppImage will not start on an older distribution** — Ubuntu 22.04 and
  earlier need FUSE 2: `sudo apt install libfuse2`. To skip FUSE entirely, run
  it with `--appimage-extract-and-run`.
- **Wayland desktop** — UartX falls back to X11 on its own, but installing
  `qt6-wayland` gives the native path and removes a warning on startup.

</details>

### Verifying a download

Each platform's assets ship with a checksum file — `SHA256SUMS-windows.txt`,
`SHA256SUMS-macos.txt` or `SHA256SUMS-linux.txt`:

```bash
sha256sum -c SHA256SUMS-linux.txt        # Linux
shasum -a 256 -c SHA256SUMS-macos.txt    # macOS
```

```powershell
Get-FileHash UartX-1.4.0-setup.exe -Algorithm SHA256    # Windows
```

## Quick start

1. Pick the **Port** and **Baud** rate in the ribbon — **Refresh** re-scans
   after you plug a device in.
2. Press **Connect** (**F2**). Traffic appears live.
3. Open *Tools > Color rules* (**Ctrl+R**, **⌘R** on a Mac) and add a rule: a
   name, a keyword your firmware prints, and a colour.
4. Open *Tools > New filter window* (**Ctrl+F**, **⌘F** on a Mac) and tick that rule. You are now
   watching only those lines, while the full log keeps running behind it.

Full walkthrough: **[docs/USAGE.md](docs/USAGE.md)**.

## What it does

- **Colour rules** — each rule is a *name*, a *keyword* and a *colour*. Any line
  containing the keyword is shown entirely in that colour. Rules are evaluated in
  order and the first match wins, so specific rules sit above general ones.
  Reorder, disable or make them case-sensitive without deleting anything.
- **Filter views, docked or floating** — a filtered view opens beside the
  terminal so you never lose sight of the full stream, and pops out into its
  own window when you want it on a second monitor.
- **Filter windows** — showing only the lines you select, by
  colour rule or by text filter. Tick several and a line shows if it matches any
  of them. Open as many windows as you need; each keeps its own selection and
  follows the live stream on its own.
- **Search what you have captured** — look back through the lines a window has
  already collected. Following pauses so results stay put, **Previous** /
  **Next** step through matches, and clearing the box resumes live following.
- **Savable filtered output** — write just the visible lines to their own file,
  with a header recording exactly which rules, filters and find text produced it.
  Independent of the session log.
- **Raw session logging** — off by default. Turn it on and UartX records the
  bytes the device sent and nothing else. A new file per port open, with
  placeholders for date, time and port name.
- **Serial terminal** — live port enumeration; configurable baud rate, data bits,
  parity, stop bits and flow control. Auto-reconnects when the device reboots or
  the adapter blips.
- **Send box with history** — type a command, press Enter, recall earlier
  commands with Up/Down. Recalled text stays editable, and history persists
  between runs.
- **Honours the device's own colours** — firmware that colour-codes its output
  with ANSI escapes is shown that way, while your colour rules still win on any
  line they match.
- **Optional display aids** — millisecond timestamps, RX/TX indicators, and
  ASCII / HEX / HEX + ASCII modes. All off by default and strictly display-only:
  switching to hex never changes which lines your rules match, and never changes
  what lands in the log.
- **Collapsible ribbon** — the controls you need while debugging, grouped and
  foldable. Optional aids stay out of the way under *Settings*.
- **Persistent configuration** — serial settings, terminal options, log setup,
  colour rules and filters are saved automatically and restored at startup. Named
  configurations let you keep a setup per board or per project.
- **CR/LF normalisation** — LF, CRLF, bare CR and LFCR all render as exactly one
  line break, including when a terminator is split across read chunks.

## Documentation

| Document | Contents |
| --- | --- |
| [docs/USAGE.md](docs/USAGE.md) | Every feature in detail, the configuration file, menus and shortcuts |
| [docs/BUILDING.md](docs/BUILDING.md) | Requirements, build and packaging targets, releases, code signing, source layout |
| [CHANGELOG.md](CHANGELOG.md) | What changed in each version |
| [CONTRIBUTING.md](CONTRIBUTING.md) | How to report a bug or propose a change |

## Building from source

Needs Qt 6.2 or newer, a C++17 compiler and CMake 3.19 or newer.

**Linux:**

```bash
sudo apt install build-essential cmake ninja-build qt6-base-dev libgl1-mesa-dev
git clone https://github.com/Shamanthpoojary/UartX.git
cd UartX
scripts/build_release.sh            # or -p deb / -p tgz / -p appimage
./build/linux/UartX
```

**macOS** (Xcode command-line tools, CMake and Qt 6 — see
[docs/BUILDING.md](docs/BUILDING.md#macos)):

```bash
git clone https://github.com/Shamanthpoojary/UartX.git
cd UartX
scripts/build_macos.sh -p dmg       # build/macos/UartX-<ver>-macos.dmg
open build/macos/UartX.app
```

**Windows:**

```
git clone https://github.com/Shamanthpoojary/UartX.git
cd UartX
scripts\build_release.bat
```

Either script produces the packages for its platform in one step. See
[docs/BUILDING.md](docs/BUILDING.md) for the detail, including the other
distributions' package names.

## Project layout

```
src/                  application sources and headers
tools/uartx-ctl/      the command Claude Code uses to ask UartX for lines
skills/uartx/         the Claude Code skill the Windows installer adds
tests/                Qt Test suites, run by CI
resources/            uartx.ico, uartx.icns, the Windows resource template, and icons/
scripts/              release build scripts and icon generator
packaging/windows/    Inno Setup template
packaging/macos/      app bundle Info.plist and the .dmg builder
packaging/linux/      desktop entry, AppStream metadata, AppImage script
docs/                 usage and build documentation
.github/workflows/    CI and release automation
```

The serial port is reached through `src/serialport.h`, a deliberately Qt-free
platform interface, with one backend per platform —
`src/serialport_win.cpp` (Win32) and `src/serialport_posix.cpp` (termios,
shared by Linux and macOS). Everything above that line is shared by every
platform, unmodified, so supporting
another operating system means adding one more backend `.cpp` and nothing else.

## Support and contact

Found a bug, or hit a device that doesn't behave? Open an
[issue](https://github.com/Shamanthpoojary/UartX/issues) — that's the best place
for anything reproducible, since the discussion stays with the code.

For anything else — questions, feature ideas, or if you'd rather not open an
issue — use the contact form:

**[Send a message](https://shamanthpoojary.vercel.app/?subject=UartX#send-message)**

It reaches me directly, and the subject arrives tagged as UartX.

If UartX saves you time, a ⭐ on GitHub helps other firmware engineers find it.

## Licence

[MIT](LICENSE) · Copyright (c) 2026 Shamanth
