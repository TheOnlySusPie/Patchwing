// SPDX-License-Identifier: GPL-3.0-or-later
#include "ThemeBridge.h"

#include <QEvent>
#include <QGuiApplication>
#include <QPalette>
#include <QStyleHints>
#include <QtMath>

#ifdef HAVE_KF6_COLORSCHEME
#include <KColorScheme>
#include <KSharedConfig>
#endif

namespace {

qreal linearize(qreal c)
{
    return (c <= 0.03928) ? (c / 12.92) : qPow((c + 0.055) / 1.055, 2.4);
}

} // namespace

ThemeBridge::ThemeBridge(QObject *parent)
    : QObject(parent)
{
    if (qGuiApp) {
        qGuiApp->installEventFilter(this);
        if (auto *hints = qGuiApp->styleHints()) {
            connect(hints, &QStyleHints::colorSchemeChanged, this, &ThemeBridge::refresh);
        }
    }
    refresh();
}

void ThemeBridge::setAppearanceMode(const QString &mode)
{
    const QString normalized = (mode == QStringLiteral("dark") || mode == QStringLiteral("light"))
        ? mode
        : QStringLiteral("system");
    if (m_appearanceMode == normalized) {
        return;
    }
    m_appearanceMode = normalized;
    emit appearanceModeChanged();
    refresh();
}

bool ThemeBridge::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == qGuiApp && event &&
        (event->type() == QEvent::ApplicationPaletteChange ||
         event->type() == QEvent::ThemeChange)) {
        refresh();
    }
    return QObject::eventFilter(watched, event);
}

QColor ThemeBridge::blend(const QColor &base, const QColor &overlay, qreal alpha)
{
    const qreal t = qBound(0.0, alpha, 1.0);
    return QColor::fromRgbF(
        base.redF() * (1.0 - t) + overlay.redF() * t,
        base.greenF() * (1.0 - t) + overlay.greenF() * t,
        base.blueF() * (1.0 - t) + overlay.blueF() * t,
        1.0
    );
}

QColor ThemeBridge::withAlpha(const QColor &color, qreal alpha)
{
    QColor out = color;
    out.setAlphaF(qBound(0.0, alpha, 1.0));
    return out;
}

qreal ThemeBridge::relativeLuminance(const QColor &color)
{
    return 0.2126 * linearize(color.redF()) +
           0.7152 * linearize(color.greenF()) +
           0.0722 * linearize(color.blueF());
}

qreal ThemeBridge::contrastRatio(const QColor &a, const QColor &b)
{
    const qreal la = relativeLuminance(a);
    const qreal lb = relativeLuminance(b);
    const qreal lighter = qMax(la, lb);
    const qreal darker = qMin(la, lb);
    return (lighter + 0.05) / (darker + 0.05);
}

QColor ThemeBridge::ensureReadable(const QColor &fg, const QColor &bg, bool isDarkBg)
{
    QColor adjusted = fg;
    for (int i = 0; i < 8 && contrastRatio(adjusted, bg) < 4.5; ++i) {
        adjusted = isDarkBg ? adjusted.lighter(115) : adjusted.darker(118);
    }
    return adjusted;
}

void ThemeBridge::refresh()
{
    QColor windowBg;
    QColor viewBg;
    QColor altBg;
    QColor windowText;
    QColor accent;
    QColor onAccent;
    QColor positive;
    QColor warning;
    QColor error;
    QColor info;

    bool usedSystemPalette = false;

#ifdef HAVE_KF6_COLORSCHEME
    if (m_appearanceMode == QStringLiteral("system")) {
        auto config = KSharedConfig::openConfig();
        const KColorScheme windowScheme(QPalette::Active, KColorScheme::Window, config);
        const KColorScheme viewScheme(QPalette::Active, KColorScheme::View, config);
        const KColorScheme selectionScheme(QPalette::Active, KColorScheme::Selection, config);

        windowBg = windowScheme.background(KColorScheme::NormalBackground).color();
        viewBg = viewScheme.background(KColorScheme::NormalBackground).color();
        altBg = windowScheme.background(KColorScheme::AlternateBackground).color();
        windowText = windowScheme.foreground(KColorScheme::NormalText).color();
        accent = selectionScheme.background(KColorScheme::NormalBackground).color();
        onAccent = selectionScheme.foreground(KColorScheme::NormalText).color();

        positive = viewScheme.foreground(KColorScheme::PositiveText).color();
        warning = viewScheme.foreground(KColorScheme::NeutralText).color();
        error = viewScheme.foreground(KColorScheme::NegativeText).color();
        info = viewScheme.foreground(KColorScheme::LinkText).color();

        m_activeSource = QStringLiteral("KDE / KColorScheme");
        usedSystemPalette = true;
    }
#endif

    if (!usedSystemPalette && m_appearanceMode == QStringLiteral("system") && qGuiApp) {
        const QPalette pal = qGuiApp->palette();
        windowBg = pal.color(QPalette::Window);
        viewBg = pal.color(QPalette::Base);
        altBg = pal.color(QPalette::AlternateBase);
        windowText = pal.color(QPalette::WindowText);
        accent = pal.color(QPalette::Highlight);
        onAccent = pal.color(QPalette::HighlightedText);
        info = pal.color(QPalette::Link);
        m_activeSource = QStringLiteral("System QPalette");
        usedSystemPalette = true;
    }

    if (usedSystemPalette) {
        m_isDark = relativeLuminance(windowBg) < 0.35;
    } else if (m_appearanceMode == QStringLiteral("light")) {
        m_isDark = false;
        m_activeSource = QStringLiteral("Light preview");
        windowBg = QColor(QStringLiteral("#F1F4F8"));
        viewBg = QColor(QStringLiteral("#FFFFFF"));
        altBg = QColor(QStringLiteral("#E9EEF4"));
        windowText = QColor(QStringLiteral("#1D2433"));
        accent = QColor(QStringLiteral("#1D6FBF"));
        onAccent = QColor(QStringLiteral("#FFFFFF"));
        positive = QColor(QStringLiteral("#1F7A4D"));
        warning = QColor(QStringLiteral("#9A5B0A"));
        error = QColor(QStringLiteral("#B4233C"));
        info = QColor(QStringLiteral("#1D6FBF"));
    } else {
        m_isDark = true;
        m_activeSource = QStringLiteral("Dark preview");
        windowBg = QColor(QStringLiteral("#1E1E2E"));
        viewBg = QColor(QStringLiteral("#2B2C3D"));
        altBg = QColor(QStringLiteral("#2B2C3D"));
        windowText = QColor(QStringLiteral("#E4E6F9"));
        accent = QColor(QStringLiteral("#CBA6F7"));
        onAccent = QColor(QStringLiteral("#181825"));
        positive = QColor(QStringLiteral("#A6E3A1"));
        warning = QColor(QStringLiteral("#FAC18F"));
        error = QColor(QStringLiteral("#F38BA8"));
        info = QColor(QStringLiteral("#89B4FA"));
    }

    if (m_isDark) {
        m_bgCanvas = windowBg;
        m_bgSidebar = windowBg.darker(122);
        // Keep cards distinctly raised above canvas regardless of theme.
        const qreal viewLum = relativeLuminance(viewBg);
        const qreal canvasLum = relativeLuminance(windowBg);
        m_bgSurface = (viewLum > canvasLum + 0.008)
            ? viewBg
            : blend(windowBg, QColor(Qt::white), 0.065);
        m_bgSurfaceRaised = blend(m_bgSurface, QColor(Qt::white), 0.075);
        m_borderSubtle = blend(m_bgSurface, QColor(Qt::white), 0.12);

        m_textPrimary = windowText;
        m_textSecondary = blend(windowText, m_bgCanvas, 0.28);
        m_textTertiary = blend(windowText, m_bgCanvas, 0.44);

        m_terminalBg = m_bgSidebar.darker(108);
        m_terminalText = m_textPrimary;
    } else {
        m_bgCanvas = windowBg;
        m_bgSidebar = blend(windowBg, QColor(QStringLiteral("#000000")), 0.045);
        m_bgSurface = (relativeLuminance(viewBg) > relativeLuminance(windowBg))
            ? viewBg
            : QColor(QStringLiteral("#FFFFFF"));
        m_bgSurfaceRaised = blend(m_bgSurface, accent, 0.08);
        m_borderSubtle = blend(m_bgCanvas, QColor(QStringLiteral("#000000")), 0.10);

        m_textPrimary = windowText;
        m_textSecondary = blend(windowText, m_bgCanvas, 0.34);
        m_textTertiary = blend(windowText, m_bgCanvas, 0.50);

        m_terminalBg = QColor(QStringLiteral("#1E222B"));
        m_terminalText = QColor(QStringLiteral("#E2E7F2"));
    }

    m_accentPrimary = accent;
    // Guarantee readable button/badge label contrast on any OS accent.
    if (contrastRatio(onAccent, m_accentPrimary) < 4.5) {
        const QColor darkCandidate(QStringLiteral("#14161F"));
        const QColor lightCandidate(QStringLiteral("#FFFFFF"));
        m_accentOnPrimary = (contrastRatio(darkCandidate, m_accentPrimary) >= contrastRatio(lightCandidate, m_accentPrimary))
            ? darkCandidate
            : lightCandidate;
    } else {
        m_accentOnPrimary = onAccent;
    }

    m_bgNavActive = blend(m_bgSidebar, m_accentPrimary, m_isDark ? 0.20 : 0.16);
    m_accentTint = blend(m_bgSurface, m_accentPrimary, m_isDark ? 0.14 : 0.12);

    // Derive hero gradient dynamically from OS base + accent so it never clashes.
    if (m_isDark) {
        m_heroStart = blend(m_bgSurface, m_accentPrimary, 0.26);
        m_heroMiddle = blend(m_bgSurface, m_accentPrimary, 0.38);
        m_heroEnd = blend(m_bgSurface, m_accentPrimary.lighter(110), 0.22);
        // Subtle cool shift on the far stop for depth, echoing the Figma reference.
        m_heroEnd = blend(m_heroEnd, QColor(QStringLiteral("#555E87")), 0.28);
        m_heroLines = withAlpha(blend(m_accentPrimary, QColor(Qt::white), 0.45), 0.85);
        m_heroTitle = QColor(QStringLiteral("#FFFFFF"));
        m_heroBody = withAlpha(QColor(QStringLiteral("#F0EEFA")), 0.90);

        m_heroWarnStart = blend(m_bgSurface, QColor(QStringLiteral("#FAB387")), 0.24);
        m_heroWarnMiddle = blend(m_bgSurface, QColor(QStringLiteral("#E09F6A")), 0.28);
        m_heroWarnEnd = blend(m_bgSurface, QColor(QStringLiteral("#B57A4B")), 0.28);
    } else {
        m_heroStart = blend(m_bgSurface, m_accentPrimary, 0.18);
        m_heroMiddle = blend(m_bgSurface, m_accentPrimary, 0.25);
        m_heroEnd = blend(m_bgSurface, m_accentPrimary, 0.32);
        m_heroLines = withAlpha(m_accentPrimary, 0.55);
        m_heroTitle = m_textPrimary;
        m_heroBody = m_textSecondary;

        m_heroWarnStart = blend(m_bgSurface, QColor(QStringLiteral("#F4A261")), 0.22);
        m_heroWarnMiddle = blend(m_bgSurface, QColor(QStringLiteral("#F4A261")), 0.28);
        m_heroWarnEnd = blend(m_bgSurface, QColor(QStringLiteral("#E76F51")), 0.26);
    }

    if (!positive.isValid()) positive = m_isDark ? QColor(QStringLiteral("#A6E3A1")) : QColor(QStringLiteral("#1F7A4D"));
    if (!warning.isValid())  warning  = m_isDark ? QColor(QStringLiteral("#FAC18F")) : QColor(QStringLiteral("#9A5B0A"));
    if (!error.isValid())    error    = m_isDark ? QColor(QStringLiteral("#F38BA8")) : QColor(QStringLiteral("#B4233C"));
    if (!info.isValid())     info     = m_isDark ? QColor(QStringLiteral("#89B4FA")) : QColor(QStringLiteral("#1D6FBF"));

    const QColor tealRaw = m_isDark ? QColor(QStringLiteral("#6ADFD2")) : QColor(QStringLiteral("#0F766E"));
    const QColor cyanRaw = m_isDark ? QColor(QStringLiteral("#89DCEB")) : QColor(QStringLiteral("#0E7490"));

    m_statusPositive = ensureReadable(positive, m_bgSurface, m_isDark);
    m_statusWarning  = ensureReadable(warning, m_bgSurface, m_isDark);
    m_statusError    = ensureReadable(error, m_bgSurface, m_isDark);
    m_statusInfo     = ensureReadable(info, m_bgSurface, m_isDark);
    m_statusTeal     = ensureReadable(tealRaw, m_bgSurface, m_isDark);
    m_statusCyan     = ensureReadable(cyanRaw, m_bgSurface, m_isDark);

    const qreal badgeAlpha = m_isDark ? 0.16 : 0.14;
    m_tintPositive = withAlpha(m_statusPositive, badgeAlpha);
    m_tintWarning  = withAlpha(m_statusWarning, badgeAlpha);
    m_tintError    = withAlpha(m_statusError, badgeAlpha);
    m_tintInfo     = withAlpha(m_statusInfo, badgeAlpha);
    m_tintTeal     = withAlpha(m_statusTeal, badgeAlpha);
    m_tintCyan     = withAlpha(m_statusCyan, badgeAlpha);

    emit themeChanged();
}
