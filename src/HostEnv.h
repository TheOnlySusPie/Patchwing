// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QProcess>
#include <QProcessEnvironment>

namespace HostEnv {

// Returns a clean host environment when running inside an AppImage so spawned
// host tools (pacman, paru, yay, flatpak, pkexec, git, systemctl, terminals)
// never load bundled AppImage Qt/glibc/OpenSSL libraries.
QProcessEnvironment cleanHostEnvironment();

// Applies cleanHostEnvironment() to a QProcess only when running inside an AppImage.
void applyToProcess(QProcess &process);

// Starts a detached process using the clean host environment when inside an AppImage.
bool startDetachedClean(const QString &program, const QStringList &arguments);

// Strips/restores AppImage runtime env vars inside a forked child before execvp().
// Async-signal-safe: uses only unsetenv()/setenv() on pre-existing strings.
void applyInChildProcess();

} // namespace HostEnv
