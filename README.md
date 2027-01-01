# Patchwing

**A modern, guided system updater for Arch-based Linux distributions.**

Patchwing turns terminal update and maintenance workflows into a calm desktop experience. It provides clear package information, guided upgrades, maintenance tools, and transparent terminal output while remaining easy to understand for newer Linux users.

> **Disclaimer:** Patchwing is an independent, unofficial project. It is not affiliated with, endorsed by, sponsored by, or an official product of CachyOS or any other distribution.

## Table of Contents

- [Features](#features)
- [Requirements](#requirements)
- [Building from Source](#building-from-source)
- [Building an AppImage](#building-an-appimage)
- [Running Patchwing](#running-patchwing)
- [Configuration](#configuration)
- [Project Structure](#project-structure)
- [Roadmap](#roadmap)
- [Acknowledgements](#acknowledgements)
- [Contributing](#contributing)
- [License](#license)

## Features

### Updates

- Check official repository updates through `checkupdates`.
- Check AUR updates with `paru` or `yay`, with optional development package updates.
- Check Flatpak updates.
- Review Arch Linux news from the Arch Linux RSS feed.
- Review package descriptions, repositories, sizes, dependencies, and upstream release notes (GitHub Releases, GitLab Releases, or Arch packaging history).
- Run interactive upgrades through a POSIX pseudo-terminal with live output.
- Review AUR `PKGBUILD` files and diffs before installing packages.
- Monitor long-running upgrades with a collapsible technical details drawer.

### System Health

- Find orphaned packages and unused Flatpak runtimes.
- Check package cache cleanup opportunities.
- Detect whether a reboot is recommended after a kernel update.
- Find `.pacnew` and `.pacsave` configuration files.
- Inspect and restart services that may need attention.

### Maintenance

- Remove selected orphaned packages.
- Clean package and Flatpak caches.
- Compare or remove `.pacnew` and `.pacsave` files.
- Selectively restart detected services.
- Review elevated-command output before continuing.

### Desktop Experience

- Native C++20 and Qt 6 / QML interface.
- Automatic KDE Plasma and system-theme integration.
- Optional **Follow system**, **Dark**, and **Light** themes.
- Crisp vector icons through a custom SVG icon provider.
- Dynamic system tray icon with update/attention badges, desktop notifications, close-to-tray, and scheduled background update checks.
- Slim themed scrollbars positioned cleanly outside card borders.
- Interactive prompts for password entry, confirmations, and generic responses.
- Package-manager command history with copyable terminal logs.
- Atomic settings saves and a backup for existing configuration files.

## Requirements

### Supported environment

Patchwing is primarily developed for **CachyOS** and other Arch-based Linux distributions using Qt 6 and a compatible desktop environment.

### Build dependencies

On Arch Linux or CachyOS:

```bash
sudo pacman -S --needed cmake ninja gcc pkgconf qt6-base qt6-declarative qt6-svg kcolorscheme kconfig pacman
```

The `KF6` packages are optional. If they are unavailable, Patchwing falls back to the standard Qt system palette.

### Runtime dependencies

The following tools enable the related features:

| Tool / package | Purpose |
| --- | --- |
| `pacman-contrib` | `checkupdates`, `paccache`, and `pacdiff` |
| `paru` or `yay` | AUR package discovery and upgrades |
| `flatpak` | Flatpak update and cleanup features |
| `archlinux-contrib` | `checkservices` detection of services that need restarting |
| `polkit` and `pkexec` | Native graphical elevation dialogs |
| `git` | AUR `PKGBUILD` change diffs |
| Terminal emulator | Opening `.pacnew` and `.pacsave` diff files |

## Building from Source

```bash
git clone https://github.com/TheOnlySusPie/Patchwing.git
cd Patchwing

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Building an AppImage

Requires `patchelf` (`sudo pacman -S --needed patchelf`) plus `linuxdeploy` and `linuxdeploy-plugin-qt` in `PATH`:

```bash
mkdir -p ~/.local/bin
curl -fL -o ~/.local/bin/linuxdeploy https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage
curl -fL -o ~/.local/bin/linuxdeploy-plugin-qt https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage
chmod +x ~/.local/bin/linuxdeploy ~/.local/bin/linuxdeploy-plugin-qt

./packaging/build-appimage.sh
```

Output: `dist/Patchwing-0.1.1-x86_64.AppImage`.

- Inside an AppImage, `packaging/AppRun` preserves the host environment and `HostEnv` restores it for external CLI tools (`pacman`, `paru`, `yay`, `flatpak`, `pkexec`, `git`, `systemctl`, terminals) so they do not load bundled AppImage libraries.
- `libalpm.so` is bundled by default (`BUNDLE_ALPM=1`). On rolling-release systems, rebuild after a major `pacman`/`libalpm` soname bump (or build with `BUNDLE_ALPM=0`).

## Running Patchwing

Run the local build:

```bash
./build/patchwing
```

Or run the AppImage:

```bash
chmod +x Patchwing-0.1.1-x86_64.AppImage
./Patchwing-0.1.1-x86_64.AppImage
```

For package operations, Patchwing uses `sudo` or `sudo-rs` by default and `pkexec` when selected. Some operations require elevated permissions and will prompt for authentication.

Patchwing prevents concurrent runs with a lock file and checks for an active Pacman database lock before starting package operations.

## Configuration

Patchwing uses the existing `arch-update.conf` format where possible and saves settings through the in-app Settings page.

- Patchwing settings are stored using `QSettings`.
- Existing `arch-update.conf` configuration is supported for shared settings.
- Before replacing an existing configuration file, Patchwing creates a `.patchwing.bak` backup.

## Project Structure

```text
assets/          SVG assets and application icons
packaging/       Desktop entry, AppStream metadata, PNG icon, AppRun, and AppImage build script
qml/             Qt Quick / QML interface and page components
src/             C++ services, process handling, configuration, host env sanitizer, and theme logic
CMakeLists.txt   Build, install, and QML module configuration
```

## Roadmap

Planned improvements include:

- A Polkit policy for fewer repeated authentication prompts.
- Pre-update Snapper / Btrfs snapshot status and reminders.
- Arch Linux and CachyOS `PKGBUILD` packaging.

## Acknowledgements

Patchwing was inspired by the workflows and conventions of:

- [Antiz96/arch-update](https://github.com/Antiz96/arch-update) — guided updates, configuration compatibility, update state, kernel checks, and service handling.
- [CachyOS/cachy-update](https://github.com/CachyOS/cachy-update) — guided terminal update behavior and CachyOS workflow integration.
- [CachyOS/packageinstaller](https://github.com/CachyOS/packageinstaller) — desktop visual and interaction inspiration.

Where third-party icons or assets are used, their licenses and attribution should be retained in `THIRD_PARTY_NOTICES.md`.

## Contributing

Bug reports and feature suggestions are welcome through GitHub Issues. When contributing code:

1. Keep changes focused and describe the behavior being updated.
2. Follow the existing C++20, Qt 6, QML, and CMake conventions.
3. Test both update discovery and maintenance behavior when relevant.
4. Document new runtime dependencies or configuration options.

## License

Patchwing is licensed under the **GNU General Public License v3.0 or later** (`GPL-3.0-or-later`). See [LICENSE](LICENSE).
