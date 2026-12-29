# ADockChimas

<p align="center">
  <a href="README.md"><img alt="PT-BR" src="https://img.shields.io/badge/README-PT--BR-green?style=for-the-badge" /></a>
  <a href="README.en.md"><img alt="English" src="https://img.shields.io/badge/README-English-blue?style=for-the-badge" /></a>
</p>

**ADockChimas** (`v1.beta-exp`) is an app dock/top bar for **KDE Plasma on Wayland**, focused on a clean look, quick controls, and desktop integration.

Based on the original **4ztexDock** project (by *furkann-ahmet*), with modifications, fixes, and customizations by **TheChimas.Alice**.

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

## How to hide the default KDE Plasma panel

To use ADockChimas as your main bar, hide the default Plasma panel:

1. Right-click the Plasma panel.
2. Select **Enter Edit Mode**.
3. Open **More Options**.
4. Under **Visibility**, choose **Auto Hide** (or remove the panel if you prefer).
5. Exit Edit Mode.

**Tip:** removing the default panel avoids overlap if you want only ADockChimas.

## Usage instructions

- **Click an app icon**: activate/minimize (depending on state/windows).
- **2+ windows for the same app**: opens a preview for selection.
- **Right-click an app**: context menu (pin/unpin, customize, etc.).
- **Launcher**: click the launcher button to open; search filters by original/custom name.
- **Frequent apps**: right-click to remove from frequent or customize.
- **Rename/icon**: available in context menus.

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
