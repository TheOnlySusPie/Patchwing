// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QColor>
#include <QObject>
#include <QString>

class ThemeBridge : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool isDark READ isDark NOTIFY themeChanged)
    Q_PROPERTY(QString appearanceMode READ appearanceMode WRITE setAppearanceMode NOTIFY appearanceModeChanged)
    Q_PROPERTY(QString activeSource READ activeSource NOTIFY themeChanged)

    Q_PROPERTY(QColor bgSidebar READ bgSidebar NOTIFY themeChanged)
    Q_PROPERTY(QColor bgCanvas READ bgCanvas NOTIFY themeChanged)
    Q_PROPERTY(QColor bgSurface READ bgSurface NOTIFY themeChanged)
    Q_PROPERTY(QColor bgSurfaceRaised READ bgSurfaceRaised NOTIFY themeChanged)
    Q_PROPERTY(QColor bgNavActive READ bgNavActive NOTIFY themeChanged)
    Q_PROPERTY(QColor borderSubtle READ borderSubtle NOTIFY themeChanged)

    Q_PROPERTY(QColor accentPrimary READ accentPrimary NOTIFY themeChanged)
    Q_PROPERTY(QColor accentOnPrimary READ accentOnPrimary NOTIFY themeChanged)
    Q_PROPERTY(QColor accentTint READ accentTint NOTIFY themeChanged)

    Q_PROPERTY(QColor heroStart READ heroStart NOTIFY themeChanged)
    Q_PROPERTY(QColor heroMiddle READ heroMiddle NOTIFY themeChanged)
    Q_PROPERTY(QColor heroEnd READ heroEnd NOTIFY themeChanged)
    Q_PROPERTY(QColor heroLines READ heroLines NOTIFY themeChanged)
    Q_PROPERTY(QColor heroTitle READ heroTitle NOTIFY themeChanged)
    Q_PROPERTY(QColor heroBody READ heroBody NOTIFY themeChanged)

    Q_PROPERTY(QColor heroWarnStart READ heroWarnStart NOTIFY themeChanged)
    Q_PROPERTY(QColor heroWarnMiddle READ heroWarnMiddle NOTIFY themeChanged)
    Q_PROPERTY(QColor heroWarnEnd READ heroWarnEnd NOTIFY themeChanged)

    Q_PROPERTY(QColor textPrimary READ textPrimary NOTIFY themeChanged)
    Q_PROPERTY(QColor textSecondary READ textSecondary NOTIFY themeChanged)
    Q_PROPERTY(QColor textTertiary READ textTertiary NOTIFY themeChanged)

    Q_PROPERTY(QColor statusPositive READ statusPositive NOTIFY themeChanged)
    Q_PROPERTY(QColor statusWarning READ statusWarning NOTIFY themeChanged)
    Q_PROPERTY(QColor statusError READ statusError NOTIFY themeChanged)
    Q_PROPERTY(QColor statusInfo READ statusInfo NOTIFY themeChanged)
    Q_PROPERTY(QColor statusTeal READ statusTeal NOTIFY themeChanged)
    Q_PROPERTY(QColor statusCyan READ statusCyan NOTIFY themeChanged)

    Q_PROPERTY(QColor tintPositive READ tintPositive NOTIFY themeChanged)
    Q_PROPERTY(QColor tintWarning READ tintWarning NOTIFY themeChanged)
    Q_PROPERTY(QColor tintError READ tintError NOTIFY themeChanged)
    Q_PROPERTY(QColor tintInfo READ tintInfo NOTIFY themeChanged)
    Q_PROPERTY(QColor tintTeal READ tintTeal NOTIFY themeChanged)
    Q_PROPERTY(QColor tintCyan READ tintCyan NOTIFY themeChanged)

    Q_PROPERTY(QColor terminalBg READ terminalBg NOTIFY themeChanged)
    Q_PROPERTY(QColor terminalText READ terminalText NOTIFY themeChanged)

public:
    explicit ThemeBridge(QObject *parent = nullptr);

    bool isDark() const { return m_isDark; }
    QString appearanceMode() const { return m_appearanceMode; }
    void setAppearanceMode(const QString &mode);
    QString activeSource() const { return m_activeSource; }

    QColor bgSidebar() const { return m_bgSidebar; }
    QColor bgCanvas() const { return m_bgCanvas; }
    QColor bgSurface() const { return m_bgSurface; }
    QColor bgSurfaceRaised() const { return m_bgSurfaceRaised; }
    QColor bgNavActive() const { return m_bgNavActive; }
    QColor borderSubtle() const { return m_borderSubtle; }

    QColor accentPrimary() const { return m_accentPrimary; }
    QColor accentOnPrimary() const { return m_accentOnPrimary; }
    QColor accentTint() const { return m_accentTint; }

    QColor heroStart() const { return m_heroStart; }
    QColor heroMiddle() const { return m_heroMiddle; }
    QColor heroEnd() const { return m_heroEnd; }
    QColor heroLines() const { return m_heroLines; }
    QColor heroTitle() const { return m_heroTitle; }
    QColor heroBody() const { return m_heroBody; }

    QColor heroWarnStart() const { return m_heroWarnStart; }
    QColor heroWarnMiddle() const { return m_heroWarnMiddle; }
    QColor heroWarnEnd() const { return m_heroWarnEnd; }

    QColor textPrimary() const { return m_textPrimary; }
    QColor textSecondary() const { return m_textSecondary; }
    QColor textTertiary() const { return m_textTertiary; }

    QColor statusPositive() const { return m_statusPositive; }
    QColor statusWarning() const { return m_statusWarning; }
    QColor statusError() const { return m_statusError; }
    QColor statusInfo() const { return m_statusInfo; }
    QColor statusTeal() const { return m_statusTeal; }
    QColor statusCyan() const { return m_statusCyan; }

    QColor tintPositive() const { return m_tintPositive; }
    QColor tintWarning() const { return m_tintWarning; }
    QColor tintError() const { return m_tintError; }
    QColor tintInfo() const { return m_tintInfo; }
    QColor tintTeal() const { return m_tintTeal; }
    QColor tintCyan() const { return m_tintCyan; }

    QColor terminalBg() const { return m_terminalBg; }
    QColor terminalText() const { return m_terminalText; }

    Q_INVOKABLE void refresh();

signals:
    void themeChanged();
    void appearanceModeChanged();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    static QColor blend(const QColor &base, const QColor &overlay, qreal alpha);
    static QColor withAlpha(const QColor &color, qreal alpha);
    static QColor ensureReadable(const QColor &fg, const QColor &bg, bool isDarkBg);
    static qreal relativeLuminance(const QColor &color);
    static qreal contrastRatio(const QColor &a, const QColor &b);

    QString m_appearanceMode = QStringLiteral("system");
    QString m_activeSource;
    bool m_isDark = true;

    QColor m_bgSidebar;
    QColor m_bgCanvas;
    QColor m_bgSurface;
    QColor m_bgSurfaceRaised;
    QColor m_bgNavActive;
    QColor m_borderSubtle;

    QColor m_accentPrimary;
    QColor m_accentOnPrimary;
    QColor m_accentTint;

    QColor m_heroStart;
    QColor m_heroMiddle;
    QColor m_heroEnd;
    QColor m_heroLines;
    QColor m_heroTitle;
    QColor m_heroBody;

    QColor m_heroWarnStart;
    QColor m_heroWarnMiddle;
    QColor m_heroWarnEnd;

    QColor m_textPrimary;
    QColor m_textSecondary;
    QColor m_textTertiary;

    QColor m_statusPositive;
    QColor m_statusWarning;
    QColor m_statusError;
    QColor m_statusInfo;
    QColor m_statusTeal;
    QColor m_statusCyan;

    QColor m_tintPositive;
    QColor m_tintWarning;
    QColor m_tintError;
    QColor m_tintInfo;
    QColor m_tintTeal;
    QColor m_tintCyan;

    QColor m_terminalBg;
    QColor m_terminalText;
};
