<p align="center">
  <img src="assets/patchwing-logo.svg" alt="Patchwing logo" width="96" />
</p>

<h1 align="center">Patchwing</h1>

<p align="center">
  <strong>A modern, guided system updater for Arch-based Linux distributions.</strong>
</p>

Patchwing brings terminal-based update and maintenance workflows into a calm, desktop-focused experience. It presents package information clearly, guides upgrades, provides system maintenance tools, and exposes terminal output in a way that is accessible to newer Linux users.

> **Disclaimer:** Patchwing is an independent, unofficial project. It is not affiliated with, endorsed by, sponsored by, or an official product of CachyOS or any other distribution.

## Table of Contents

- [Screenshots](#screenshots)
- [Features](#features)
- [Requirements](#requirements)
- [Download and Install](#download-and-install)
- [Build from Source](#build-from-source)
- [Build an AppImage](#build-an-appimage)
- [Run Patchwing](#run-patchwing)
- [Configuration](#configuration)
- [Project Structure](#project-structure)
- [Roadmap](#roadmap)
- [Acknowledgements](#acknowledgements)
- [Contributing](#contributing)
- [License](#license)

## Screenshots

<table>
  <tr>
    <td width="50%" align="center">
      <img src="assets/screenshots/overview.png" alt="Patchwing Overview page" /><br />
      <sub><strong>Overview</strong> — status banner, important updates, and system health</sub>
    </td>
    <td width="50%" align="center">
      <img src="assets/screenshots/updates.png" alt="Patchwing Updates page" /><br />
      <sub><strong>Review updates</strong> — source filters, version transitions, and download sizes</sub>
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <img src="assets/screenshots/package-details.png" alt="Patchwing Package Details modal" /><br />
      <sub><strong>Package details &amp; release notes</strong> — metadata, dependencies, and changelog bullets</sub>
    </td>
    <td width="50%" align="center">
      <img src="assets/screenshots/updating.png" alt="Patchwing Updating page with terminal drawer" /><br />
      <sub><strong>Guided upgrade</strong> — progress steps, live terminal drawer, and PKGBUILD review prompt</sub>
    </td>
  </tr>
</table>

<p align="center">
  <sub><em>Rendered directly from Patchwing's Qt 6 / QML UI (Dark theme) with representative sample package data. Patchwing adapts automatically to your OS / KDE Plasma color scheme.</em></sub>
</p>

## Features

### Updates

- Check official repository updates with `checkupdates`.
- Check AUR updates with `paru` or `yay`, including optional development package updates.
- Check for Flatpak updates.
- Review current Arch Linux news through the official RSS feed.
- Inspect package descriptions, repositories, sizes, dependencies, and upstream release notes from GitHub Releases, GitLab Releases, or Arch packaging history.
- Run interactive upgrades in a POSIX pseudo-terminal with live output.
- Review AUR `PKGBUILD` files and diffs before installing packages.
- Monitor long-running upgrades through a collapsible technical details panel.

### System Health

- Identify orphaned packages and unused Flatpak runtimes.
- Find opportunities to clean the package cache.
- Detect when a reboot is recommended after a kernel update.
- Locate `.pacnew` and `.pacsave` configuration files.
- Inspect and restart services that may require attention.

### Maintenance

- Remove selected orphaned packages.
- Clean package and Flatpak caches.
- Compare or remove `.pacnew` and `.pacsave` files.
- Restart selected detected services.
- Review elevated command output before continuing.

### Desktop Experience

- Native C++20 and Qt 6 / QML interface.
- Automatic integration with KDE Plasma and the system theme.
- Optional **Follow System**, **Dark**, and **Light** themes.
- Crisp vector icons supplied through a custom SVG icon provider.
- A dynamic system tray icon with update and attention badges, desktop notifications, close-to-tray support, and scheduled background update checks.
- Slim, themed scrollbars positioned cleanly outside card borders.
- Interactive prompts for password entry, confirmations, and generic responses.
- Package-manager command history with copyable terminal logs.
- Atomic settings saves and automatic backups for existing configuration files.

## Requirements

### Supported Environment

Patchwing is primarily developed for **CachyOS** and other Arch-based Linux distributions running Qt 6 and a compatible desktop environment.

### Build Dependencies

On Arch Linux or CachyOS:

```bash
sudo pacman -S --needed cmake ninja gcc pkgconf qt6-base qt6-declarative qt6-svg kcolorscheme kconfig pacman
```

The `KF6` packages are optional. If they are unavailable, Patchwing falls back to the standard Qt system palette.

### Runtime Dependencies

The following tools enable the corresponding features:

| Package or tool | Purpose |
| --- | --- |
| `pacman-contrib` | Provides `checkupdates`, `paccache`, and `pacdiff` |
| `paru` or `yay` | Discovers and upgrades AUR packages |
| `flatpak` | Supports Flatpak updates and cleanup |
| `archlinux-contrib` | Enables `checkservices` detection for services that require restarting |
| `polkit` and `pkexec` | Provide native graphical privilege elevation |
| `git` | Displays AUR `PKGBUILD` changes |
| Terminal emulator | Opens `.pacnew` and `.pacsave` files for comparison |

## Download and Install

> **Availability:** Prebuilt Patchwing releases are currently available only as `x86_64` AppImages. You can also [build from source](#build-from-source). Arch Linux / CachyOS AUR packaging is planned.

### 1. Download the Latest Release

1. Open the [Patchwing releases page](https://github.com/TheOnlySusPie/Patchwing/releases).
2. Under the latest release, download `Patchwing-0.1.1-x86_64.AppImage` or the newest version listed.
3. *(Optional)* Verify the checksum shown in the release notes:

```bash
sha256sum Patchwing-0.1.1-x86_64.AppImage
```

### 2. Run as a Standalone Executable

Make the file executable and launch it directly. No installation is required:

```bash
chmod +x Patchwing-0.1.1-x86_64.AppImage
./Patchwing-0.1.1-x86_64.AppImage
```

### 3. Add Patchwing to the Desktop

To launch Patchwing from the application menu and allow desktop environments such as KDE Plasma on Wayland to resolve its taskbar and notification icon correctly:

1. Move the AppImage to a permanent location and make it executable:

```bash
mkdir -p ~/Applications
mv Patchwing-0.1.1-x86_64.AppImage ~/Applications/Patchwing.AppImage
chmod +x ~/Applications/Patchwing.AppImage
```

2. Install the application icon. If the repository is cloned locally, copy the packaged icon:

```bash
mkdir -p ~/.local/share/icons/hicolor/256x256/apps
cp /path/to/Patchwing/packaging/org.patchwing.updater.png ~/.local/share/icons/hicolor/256x256/apps/org.patchwing.updater.png
```

Otherwise, download the icon from the repository and place it at the same location.

3. Create `~/.local/share/applications/org.patchwing.updater.desktop`, replacing `<your-username>` with your actual username:

```ini
[Desktop Entry]
Type=Application
Name=Patchwing
GenericName=System Updater
Comment=Guided visual system updater for Arch-based Linux and CachyOS
Exec=/home/<your-username>/Applications/Patchwing.AppImage
Icon=org.patchwing.updater
Terminal=false
Categories=System;PackageManager;
Keywords=update;upgrade;pacman;aur;flatpak;cachyos;arch;system;
StartupNotify=true
StartupWMClass=patchwing
```

4. Refresh the desktop application menu database:

```bash
update-desktop-database ~/.local/share/applications
```

> **Tip:** A GUI AppImage manager such as **Gear Lever** can integrate AppImages and help manage updates. To update Patchwing manually, replace `~/Applications/Patchwing.AppImage` with the new AppImage file.

## Build from Source

```bash
git clone https://github.com/TheOnlySusPie/Patchwing.git
cd Patchwing

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Build an AppImage

An AppImage build requires `patchelf` (`sudo pacman -S --needed patchelf`) as well as `linuxdeploy` and `linuxdeploy-plugin-qt` available in `PATH`:

```bash
mkdir -p ~/.local/bin
curl -fL -o ~/.local/bin/linuxdeploy https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage
curl -fL -o ~/.local/bin/linuxdeploy-plugin-qt https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage
chmod +x ~/.local/bin/linuxdeploy ~/.local/bin/linuxdeploy-plugin-qt

./packaging/build-appimage.sh
```

Output: `dist/Patchwing-0.1.1-x86_64.AppImage`.

- Inside the AppImage, `packaging/AppRun` preserves the host environment. Its `HostEnv` handling restores the environment for external CLI tools, including `pacman`, `paru`, `yay`, `flatpak`, `pkexec`, `git`, `systemctl`, and terminal applications, preventing bundled AppImage libraries from being loaded by them.
- `libalpm.so` is bundled by default (`BUNDLE_ALPM=1`). On rolling-release systems, rebuild Patchwing after a major `pacman`/`libalpm` soname change, or build with `BUNDLE_ALPM=0`.

## Run Patchwing

Run the local build:

```bash
./build/patchwing
```

Or run the downloaded AppImage. See [Download and Install](#download-and-install) to add it to the application menu:

```bash
chmod +x Patchwing-0.1.1-x86_64.AppImage
./Patchwing-0.1.1-x86_64.AppImage
```

For package operations, Patchwing uses `sudo` or `sudo-rs` by default and `pkexec` when selected. Some operations require elevated permissions and will prompt for authentication.

Patchwing prevents concurrent runs by using a lock file and checks for an active Pacman database lock before starting package operations.

## Configuration

Patchwing uses the existing `arch-update.conf` format where possible and saves settings through the in-app Settings page.

- Patchwing settings are stored using `QSettings`.
- Existing `arch-update.conf` configuration is supported for shared settings.
- Before replacing an existing configuration file, Patchwing creates a `.patchwing.bak` backup.

## Project Structure

```text
assets/          SVG assets, application icons, and README screenshots
packaging/       Desktop entry, AppStream metadata, PNG icon, AppRun, and AppImage build script
qml/             Qt Quick / QML interface and page components
src/             C++ services, process handling, configuration, host environment handling, and theme logic
CMakeLists.txt   Build, install, and QML module configuration
```

## Roadmap

Planned improvements include:

- A Polkit policy to reduce repeated authentication prompts.
- Pre-update Snapper / Btrfs snapshot status and reminders.
- Arch Linux and CachyOS `PKGBUILD` packages.

## Acknowledgements

Patchwing was inspired by the workflows and conventions of:

- [Antiz96/arch-update](https://github.com/Antiz96/arch-update) — guided updates, configuration compatibility, update state, kernel checks, and service handling.
- [CachyOS/cachy-update](https://github.com/CachyOS/cachy-update) — guided terminal update behavior and CachyOS workflow integration.
- [CachyOS/packageinstaller](https://github.com/CachyOS/packageinstaller) — desktop visual and interaction inspiration.

When third-party icons or assets are used, their licenses and attribution should be retained in `THIRD_PARTY_NOTICES.md`.

## Contributing

Bug reports and feature suggestions are welcome through GitHub Issues. When contributing code:

1. Keep changes focused and clearly describe the behavior being updated.
2. Follow the existing C++20, Qt 6, QML, and CMake conventions.
3. Test update discovery and maintenance behavior where applicable.
4. Document new runtime dependencies or configuration options.

## License

Patchwing is licensed under the **GNU General Public License v3.0 or later** (`GPL-3.0-or-later`). See [LICENSE](LICENSE).
