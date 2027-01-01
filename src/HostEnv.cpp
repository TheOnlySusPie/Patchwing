// SPDX-License-Identifier: GPL-3.0-or-later
#include "HostEnv.h"

#include <cstdlib>

namespace {

bool isRunningInAppImage()
{
    return std::getenv("APPIMAGE") != nullptr || std::getenv("APPDIR") != nullptr;
}

void restoreOrUnset(QProcessEnvironment &env, const char *var, const char *origVar)
{
    const char *orig = std::getenv(origVar);
    if (orig && orig[0] != '\0') {
        env.insert(QString::fromLatin1(var), QString::fromLocal8Bit(orig));
    } else {
        env.remove(QString::fromLatin1(var));
    }
}

void restoreOrUnsetPosix(const char *var, const char *origVar)
{
    const char *orig = std::getenv(origVar);
    if (orig && orig[0] != '\0') {
        ::setenv(var, orig, 1);
    } else {
        ::unsetenv(var);
    }
}

} // namespace

namespace HostEnv {

QProcessEnvironment cleanHostEnvironment()
{
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    if (!isRunningInAppImage()) {
        return env;
    }

    restoreOrUnset(env, "LD_LIBRARY_PATH", "PATCHWING_ORIG_LD_LIBRARY_PATH");
    restoreOrUnset(env, "LD_PRELOAD", "PATCHWING_ORIG_LD_PRELOAD");
    restoreOrUnset(env, "QT_PLUGIN_PATH", "PATCHWING_ORIG_QT_PLUGIN_PATH");
    restoreOrUnset(env, "QT_QPA_PLATFORM_PLUGIN_PATH", "PATCHWING_ORIG_QT_QPA_PLATFORM_PLUGIN_PATH");
    restoreOrUnset(env, "QML2_IMPORT_PATH", "PATCHWING_ORIG_QML2_IMPORT_PATH");
    restoreOrUnset(env, "QML_IMPORT_PATH", "PATCHWING_ORIG_QML_IMPORT_PATH");
    restoreOrUnset(env, "XDG_DATA_DIRS", "PATCHWING_ORIG_XDG_DATA_DIRS");

    env.remove(QStringLiteral("APPDIR"));
    env.remove(QStringLiteral("APPIMAGE"));
    env.remove(QStringLiteral("ARGV0"));
    env.remove(QStringLiteral("OWD"));
    env.remove(QStringLiteral("PATCHWING_ORIG_LD_LIBRARY_PATH"));
    env.remove(QStringLiteral("PATCHWING_ORIG_LD_PRELOAD"));
    env.remove(QStringLiteral("PATCHWING_ORIG_QT_PLUGIN_PATH"));
    env.remove(QStringLiteral("PATCHWING_ORIG_QT_QPA_PLATFORM_PLUGIN_PATH"));
    env.remove(QStringLiteral("PATCHWING_ORIG_QML2_IMPORT_PATH"));
    env.remove(QStringLiteral("PATCHWING_ORIG_QML_IMPORT_PATH"));
    env.remove(QStringLiteral("PATCHWING_ORIG_XDG_DATA_DIRS"));

    return env;
}

void applyToProcess(QProcess &process)
{
    if (isRunningInAppImage()) {
        process.setProcessEnvironment(cleanHostEnvironment());
    }
}

bool startDetachedClean(const QString &program, const QStringList &arguments)
{
    if (!isRunningInAppImage()) {
        return QProcess::startDetached(program, arguments);
    }
    QProcess proc;
    proc.setProgram(program);
    proc.setArguments(arguments);
    proc.setProcessEnvironment(cleanHostEnvironment());
    return proc.startDetached();
}

void applyInChildProcess()
{
    if (!isRunningInAppImage()) {
        return;
    }

    restoreOrUnsetPosix("LD_LIBRARY_PATH", "PATCHWING_ORIG_LD_LIBRARY_PATH");
    restoreOrUnsetPosix("LD_PRELOAD", "PATCHWING_ORIG_LD_PRELOAD");
    restoreOrUnsetPosix("QT_PLUGIN_PATH", "PATCHWING_ORIG_QT_PLUGIN_PATH");
    restoreOrUnsetPosix("QT_QPA_PLATFORM_PLUGIN_PATH", "PATCHWING_ORIG_QT_QPA_PLATFORM_PLUGIN_PATH");
    restoreOrUnsetPosix("QML2_IMPORT_PATH", "PATCHWING_ORIG_QML2_IMPORT_PATH");
    restoreOrUnsetPosix("QML_IMPORT_PATH", "PATCHWING_ORIG_QML_IMPORT_PATH");
    restoreOrUnsetPosix("XDG_DATA_DIRS", "PATCHWING_ORIG_XDG_DATA_DIRS");

    ::unsetenv("APPDIR");
    ::unsetenv("APPIMAGE");
    ::unsetenv("ARGV0");
    ::unsetenv("OWD");
    ::unsetenv("PATCHWING_ORIG_LD_LIBRARY_PATH");
    ::unsetenv("PATCHWING_ORIG_LD_PRELOAD");
    ::unsetenv("PATCHWING_ORIG_QT_PLUGIN_PATH");
    ::unsetenv("PATCHWING_ORIG_QT_QPA_PLATFORM_PLUGIN_PATH");
    ::unsetenv("PATCHWING_ORIG_QML2_IMPORT_PATH");
    ::unsetenv("PATCHWING_ORIG_QML_IMPORT_PATH");
    ::unsetenv("PATCHWING_ORIG_XDG_DATA_DIRS");
}

} // namespace HostEnv
