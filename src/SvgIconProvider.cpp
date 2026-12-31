// SPDX-License-Identifier: GPL-3.0-or-later
#include "SvgIconProvider.h"

#include <QColor>
#include <QPainter>
#include <QRegularExpression>
#include <QSvgRenderer>

SvgIconProvider::SvgIconProvider()
    : QQuickImageProvider(QQuickImageProvider::Image)
{
}

QImage SvgIconProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    // Format: "<iconName>/<hexColor>" (hexColor without '#', rrggbb or aarrggbb)
    const int slash = id.lastIndexOf(QLatin1Char('/'));
    const QString name = (slash >= 0) ? id.left(slash) : id;
    const QString hex = (slash >= 0) ? id.mid(slash + 1) : QString();

    static const QRegularExpression safeNameRe(QStringLiteral("^[a-z0-9-]+$"));
    if (!safeNameRe.match(name).hasMatch()) {
        return {};
    }

    QString resPath;
    if (name == QStringLiteral("signal-contours")) {
        resPath = QStringLiteral(":/qt/qml/Patchwing/assets/signal-contours.svg");
    } else {
        resPath = QStringLiteral(":/qt/qml/Patchwing/assets/icons/") + name + QStringLiteral(".svg");
    }

    QSvgRenderer renderer(resPath);
    if (!renderer.isValid()) {
        return {};
    }

    QSize baseSize = renderer.defaultSize();
    if (!baseSize.isValid() || baseSize.isEmpty()) {
        baseSize = QSize(24, 24);
    }

    QSize targetSize = requestedSize;
    if (targetSize.width() <= 0 || targetSize.height() <= 0) {
        targetSize = baseSize * 2;
    } else {
        targetSize = baseSize.scaled(targetSize, Qt::KeepAspectRatio);
    }
    if (targetSize.width() < 1) targetSize.setWidth(1);
    if (targetSize.height() < 1) targetSize.setHeight(1);

    if (size) {
        *size = targetSize;
    }

    QImage img(targetSize, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    QPainter painter(&img);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    renderer.render(&painter, QRectF(QPointF(0, 0), QSizeF(targetSize)));

    if (!hex.isEmpty()) {
        const QColor tint = QColor::fromString(QStringLiteral("#") + hex);
        if (tint.isValid()) {
            painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
            painter.fillRect(img.rect(), tint);
        }
    }
    painter.end();

    return img;
}
