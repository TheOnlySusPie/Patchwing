# Patchwing

An unofficial, community-built visual system updater GUI for Arch-based Linux distributions and CachyOS. Patchwing turns interactive terminal update and maintenance workflows (such as `cachy-update` / `arch-update`) into a calm, guided, newcomer-friendly desktop experience — while keeping full transparency with a collapsible terminal drawer and in-app `PKGBUILD` viewer.

> **Trademark Notice:** Patchwing is an independent open-source project and is **not** affiliated with, endorsed by, sponsored by, or an official product of CachyOS. "CachyOS" and the CachyOS logo are trademarks of the CachyOS project.

## Features (v0.1.0)
- **Native C++20 + Qt 6 / QML** desktop application with custom `SvgIconProvider` vector rendering (crisp anti-aliased icons across Wayland, X11, and any GPU).
- **Follows your OS / KDE Plasma theme dynamically** via `KF6::ColorScheme` (with automatic `QPalette` fallback on non-KDE desktops), plus an optional `Follow system` / `Dark` / `Light` override persisted via `QSettings`.
- **Update & health discovery:**
  - Official repository updates via `checkupdates`, enriched read-only via `libalpm` (descriptions, repos, download sizes).
  - AUR updates via `paru` / `yay` (with optional `--devel` toggle).
  - Flatpak updates via `flatpak remote-ls --updates`.
  - Arch Linux RSS news feed with unread tracking and expandable in-app reader.
  - Orphan packages (`pacman -Qtdq` + `libalpm` sizes), package cache savings (`paccache -d`), kernel reboot check (`/usr/lib/modules/<kernel>/vmlinuz`), `.pacnew`/`.pacsave` scan (`pacdiff -o`), and on-demand elevated `checkservices` scan with `systemctl` description fallbacks and category icons.
- **Guided interactive upgrade engine (`PtyRunner`):**
  - POSIX PTY (`openpty` + `fork`/`execvp`, no shell-string interpolation), `QLockFile` concurrency guard, and `/var/lib/pacman/db.lck` check.
  - Live progress parsing, ANSI/CRLF normalization (collapses blank redraw lines), dynamic-height collapsible monospace `Technical details` drawer with `Copy log`.
  - Interactive prompt handling for masked password entry (never logged), `[Y/n]` / `[y/N]` confirmations, generic replies, and multi-package AUR `PKGBUILD` + `git show` diff review inside `PkgbuildModal`.
  - Uses `--sudoloop` with `sudo`/`sudo-rs` (single password prompt across long AUR builds) or `--sudo pkexec` when `pkexec` is selected (native Polkit/biometric dialogs), and combines both `paccache` passes into one elevated invocation.
  - Updates `~/.local/state/arch-update/last_update_run` on successful upgrades.
- **Maintenance & configuration:**
  - Selective orphan removal (`Select all` / `Deselect all` + `pacman -Rns`), unused Flatpak check/clean, `paccache` cleanup.
  - `.pacnew` / `.pacsave` diff launcher (`DiffProg` in detected terminal) and confirmed removal.
  - On-demand `checkservices` scan, selective service restarts (`Select all` / `Deselect all`), `NetworkManager.service` unchecked by default, and two-step confirmed reboot.
  - Editable Settings UI matching `arch-update.conf` with atomic `QSaveFile` saves and one-time `.patchwing.bak` backup.

## Requirements

### Build dependencies (Arch / CachyOS)
```bash
sudo pacman -S --needed cmake ninja gcc pkgconf qt6-base qt6-declarative qt6-svg kcolorscheme kconfig pacman
```

### Runtime tools
- `pacman-contrib` (`checkupdates`, `paccache`, `pacdiff`)
- Optional: `paru` or `yay` (AUR), `flatpak`, `checkservices` (service restart detection), `polkit` (`pkexec` / native auth dialog), `git` (for `PKGBUILD` change diffs), and a terminal emulator (`konsole`, `alacritty`, etc.) for `.pacnew` diffs.

## Build & Run

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/patchwing
```

## Roadmap (Post-v0.1.0)
- Polkit policy file (`org.patchwing.updater.policy`) with `auth_admin_keep` for one single native/biometric prompt across all elevated operations.
- Snapper pre-update Btrfs snapshot status & reminder card.
- `.desktop` entry, installed app icon, system tray / timer integration, and an Arch/CachyOS `PKGBUILD`.

## Acknowledgements & Credits
- **[Antiz96/arch-update](https://github.com/Antiz96/arch-update)** & **[CachyOS/cachy-update](https://github.com/CachyOS/cachy-update)** (`GPL-3.0-or-later`) — inspired Patchwing's guided update stages, `arch-update.conf` compatibility, `last_update_run` state convention, kernel reboot check, and `checkservices` ignore list.
- **[CachyOS/packageinstaller](https://github.com/CachyOS/packageinstaller)** (`GPL-3.0-or-later`) — visual layout and UX inspiration so Patchwing feels cohesive on CachyOS desktops.
- Patchwing's name and origami swift logo (`assets/patchwing-logo.svg`) are original works for this project.
- Note: Monochrome UI icons in `assets/icons/` were exported from the project's Figma design mockup (if any third-party icon set such as Lucide/Feather is used in releases, keep its attribution/license in `THIRD_PARTY_NOTICES.md`).

## Support
Patchwing is free and open-source software. If you'd like to support future development, a voluntary donation link (e.g., GitHub Sponsors / Ko-fi / Liberapay) can be added here later — donations are completely optional and never unlock gated features.

## License
Licensed under the **GNU General Public License v3.0 or later** (`GPL-3.0-or-later`). See [LICENSE](LICENSE).
