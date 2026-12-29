# ADockChimas

<p align="center">
  <a href="README.md"><img alt="PT-BR" src="https://img.shields.io/badge/README-PT--BR-green?style=for-the-badge" /></a>
  <a href="README.en.md"><img alt="English" src="https://img.shields.io/badge/README-English-blue?style=for-the-badge" /></a>
</p>

**ADockChimas** (`v1.beta-exp`) is an app dock/top bar for **KDE Plasma on Wayland**, focused on a clean look, quick controls, and desktop integration.

Based on the original **4ztexDock** project (by *furkann-ahmet*), with modifications, fixes, and customizations by **TheChimas.Alice**.

> **Explicit fork:** this project is a fork/derivative of 4ztexDock and is only intended to provide a second version of the original dock, with my personal adaptations and tweaks.

> **Language:** for now ADockChimas is fully in **PT-BR**; multi-language support is coming soon.

## Description

ADockChimas works as a full-width top bar (dock/panel style) for Plasma Wayland. It brings together the app launcher, pinned apps, open windows, clock, and system controls in a compact interface.

## Features

- Full-width top bar for Plasma Wayland
- App launcher with search, frequent apps, and context menu
- Pin/unpin apps from the dock or launcher
- Per-app customization (name and icon)
- Window control (activate/minimize/focus/preview)
- Clock/date
- Quick controls (audio/network/bluetooth/notifications/power, depending on system)
- Automatic app list refresh when `.desktop` files are installed/removed
- Better window matching (desktopId/cmdline) to avoid duplicate icons/broken pins

## Installation tutorial

### 1) Dependencies (Ubuntu/Debian/KDE example)

Install Qt/KDE/Wayland build dependencies (package names may vary by distro):

```bash
sudo apt update
sudo apt install -y build-essential qt6-base-dev qt6-tools-dev qt6-tools-dev-tools \
  liblayershellqtinterface-dev libxkbcommon-dev
```

> If a package is missing on your distro, use `qmake6`/compiler errors to identify the correct package name.

### 2) Clone the repository

```bash
git clone https://github.com/MalvxOfficial/ADockChimas.git
cd ADockChimas
```

### 3) Build

```bash
qmake6 ADockChimas.pro
make -j$(nproc)
```

### 4) Run

```bash
./ADockChimas
```

### 5) Install (local user)

```bash
mkdir -p ~/.local/bin
cp -f ADockChimas ~/.local/bin/ADockChimas
```

### 6) (Optional) Autostart

Create a `.desktop` file in `~/.config/autostart/` pointing to `~/.local/bin/ADockChimas`.

## How to permanently hide the default KDE Plasma panel

Ready-to-use files in this repo: [`scripts/dock-autoselect`](scripts/dock-autoselect) and [`scripts/dock-autoselect.desktop`](scripts/dock-autoselect.desktop) (optional: [`scripts/plasmashell-watchdog.sh`](scripts/plasmashell-watchdog.sh) + [`scripts/plasmashell-watchdog.desktop`](scripts/plasmashell-watchdog.desktop)).

> Plasma panel's **Auto Hide** option **does not work well** for this use case. The definitive solution is to remove Plasma panels at login and keep ADockChimas running.

Create the script `~/.local/bin/dock-autoselect`:

```bash
mkdir -p ~/.local/bin
cat > ~/.local/bin/dock-autoselect << 'SCRIPT'
#!/usr/bin/env bash
set -u

# Watchdog: restarts ADockChimas if it crashes (e.g. Wayland connection broken).
# Prevents multiple instances.

LOCKDIR="${XDG_RUNTIME_DIR:-/tmp}/adockchimas-watchdog.lock"
exec 9>"$LOCKDIR"
if ! flock -n 9; then
  exit 0
fi

log(){ printf '%s %s
' "$(date -Is)" "$*" >> "${TMPDIR:-/tmp}/adockchimas-watchdog.log"; }

hide_plasma_panels() {
  local qdbus=""
  qdbus="$(command -v qdbus6 || command -v qdbus-qt6 || command -v qdbus || true)"
  [[ -n "$qdbus" ]] || return 0
  for _ in $(seq 1 20); do
    if "$qdbus" org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript 'print("ok")' >/dev/null 2>&1; then
      break
    fi
    sleep 1
  done
  "$qdbus" org.kde.plasmashell /PlasmaShell org.kde.PlasmaShell.evaluateScript '
    var ps = panels();
    for (var i = ps.length - 1; i >= 0; i--) { ps[i].remove(); }
    print("removed");
  ' >/dev/null 2>&1 || true
}

hide_plasma_panels &

cd "$HOME" || exit 1
while true; do
  $HOME/.local/bin/ADockChimas "$@" >>"${TMPDIR:-/tmp}/adockchimas-watchdog.out" 2>>"${TMPDIR:-/tmp}/adockchimas-watchdog.err"
  code=$?
  log "ADockChimas exited code=$code; restarting in 2s"
  sleep 2
done
SCRIPT
chmod +x ~/.local/bin/dock-autoselect
```

Then create the autostart file `~/.config/autostart/dock-autoselect.desktop`:

```bash
mkdir -p ~/.config/autostart
cat > ~/.config/autostart/dock-autoselect.desktop << 'DESK'
[Desktop Entry]
Type=Application
Name=Dock (ADockChimas + hide Plasma)
Comment=Starts ADockChimas and hides Plasma panels
Exec=sh -c '$HOME/.local/bin/dock-autoselect'
Icon=preferences-desktop-icons
Terminal=false
OnlyShowIn=KDE;
X-GNOME-Autostart-enabled=true
DESK
```

This script hides/removes Plasma panels and keeps ADockChimas running (auto-restarts if it crashes).

## Usage instructions

- **Click an app icon**: activate/minimize (depending on state/windows).
- **2+ windows for the same app**: opens a preview for selection.
- **Right-click an app**: context menu (pin/unpin, customize, etc.).
- **Launcher**: click the launcher button to open; search filters by original/custom name.
- **Frequent apps**: right-click to remove from frequent or customize.
- **Rename/icon**: available in context menus.

## Known issues (v1.beta-exp)

- The **Win/Super/Meta** key does **not** open the ADockChimas launcher menu yet (will be fixed soon).
- Sometimes **KWin/Plasma** may crash. If you use the watchdog script (`dock-autoselect`), ADockChimas restarts automatically; for Plasma you can optionally use a `plasmashell` watchdog to restart it when it hangs/crashes.

### (Optional) plasmashell watchdog

```bash
mkdir -p ~/.local/bin
cat > ~/.local/bin/plasmashell-watchdog.sh << 'SCRIPT'
#!/bin/bash
# Plasmashell watchdog: restarts if missing or frozen (no DBus response).
INTERVAL=3
PING_TIMEOUT=5
FAIL_LIMIT=3
DSTATE_LIMIT=5
BOOT_GRACE=45
LOG_FILE="${XDG_STATE_HOME:-$HOME/.local/state}/plasmashell-watchdog.log"
fails=0
d_fails=0
grace_until=$(( $(date +%s) + BOOT_GRACE ))
mkdir -p "$(dirname "$LOG_FILE")"
log() { local msg="$(date '+%F %T') $*"; echo "$msg" >> "$LOG_FILE"; logger -t plasmashell-watchdog "$*"; }
start_plasma() { log "starting plasmashell"; nohup plasmashell --replace >/dev/null 2>&1 & disown; fails=0; d_fails=0; grace_until=$(( $(date +%s) + BOOT_GRACE )); }
dbus_ping() {
  if command -v qdbus6 >/dev/null 2>&1; then timeout "$PING_TIMEOUT" qdbus6 org.kde.plasmashell /PlasmaShell org.freedesktop.DBus.Peer.Ping >/dev/null 2>&1
  elif command -v qdbus >/dev/null 2>&1; then timeout "$PING_TIMEOUT" qdbus org.kde.plasmashell /PlasmaShell org.freedesktop.DBus.Peer.Ping >/dev/null 2>&1
  elif command -v gdbus >/dev/null 2>&1; then timeout "$PING_TIMEOUT" gdbus call --session --dest org.kde.plasmashell --object-path /PlasmaShell --method org.freedesktop.DBus.Peer.Ping >/dev/null 2>&1
  else return 0; fi
}
kill_plasma() { local pid="$1" reason="$2"; log "killing plasmashell (pid=$pid reason=$reason)"; kill -KILL "$pid" 2>/dev/null; killall -9 plasmashell 2>/dev/null; }
while true; do
  pid=$(pgrep -x -n plasmashell)
  if [ -z "$pid" ]; then log "plasmashell not running"; start_plasma; sleep "$INTERVAL"; continue; fi
  state=$(ps -o stat= -p "$pid" 2>/dev/null | tr -d ' ')
  wchan=$(ps -o wchan= -p "$pid" 2>/dev/null | tr -d ' ')
  if [[ "$state" == Z* ]]; then kill_plasma "$pid" "zombie state=$state"; start_plasma; sleep "$INTERVAL"; continue; fi
  if [[ "$state" == D* ]]; then d_fails=$((d_fails + 1)); log "plasmashell in D-state ($d_fails/$DSTATE_LIMIT state=$state wchan=$wchan pid=$pid)"; if [ "$d_fails" -ge "$DSTATE_LIMIT" ]; then kill_plasma "$pid" "persistent D-state state=$state wchan=$wchan"; start_plasma; fi; sleep "$INTERVAL"; continue; else d_fails=0; fi
  if [ "$(date +%s)" -lt "$grace_until" ]; then sleep "$INTERVAL"; continue; fi
  if dbus_ping; then fails=0; else fails=$((fails + 1)); log "plasmashell no DBus response ($fails/$FAIL_LIMIT state=$state wchan=$wchan pid=$pid)"; if [ "$fails" -ge "$FAIL_LIMIT" ]; then kill_plasma "$pid" "no DBus response"; start_plasma; fi; fi
  sleep "$INTERVAL"
done
SCRIPT
chmod +x ~/.local/bin/plasmashell-watchdog.sh
```

Autostart `~/.config/autostart/plasmashell-watchdog.desktop`:

```ini
[Desktop Entry]
Type=Application
Name=Plasmashell Watchdog
Exec=sh -c '$HOME/.local/bin/plasmashell-watchdog.sh'
Terminal=false
X-GNOME-Autostart-enabled=true
```

## Changelog

See the full changelog in [CHANGELOG.md](CHANGELOG.md).

### Recent summary (ADockChimas v1.beta-exp)

- Full rebrand to **ADockChimas** (binary/config/services/paths).
- Fixed KWin bridge/actions (no dependency on quota-limited `/tmp`; scripts in `~/.cache`).
- Instant launcher open + automatic app list refresh.
- App dedupe and better window matching (desktopId/cmdline).
- Context menus in launcher and frequent apps.
- Name priority: `Name[pt_BR]` → `Name[pt]` → original `Name`.
- "About" menu with credits.

## Credits

- **Original/base project:** [furkann-ahmet/4ztexDock](https://github.com/furkann-ahmet/4ztexDock)
- **Modifications, fixes, and customizations:** **TheChimas.Alice** (ADockChimas)

## License

GPL-3.0 (same as the base project). See [LICENSE](LICENSE).
