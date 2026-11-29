#include "app/AppIcon.h"

#include <QDir>
#include <QImage>
#include <QImageWriter>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

namespace fp {

QImage appIconImage(int size)
{
    QImage img(size, size, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(size / 24.0, size / 24.0);

    // Graphite tile with a soft top-down sheen (matches resources/*.svg)
    const QRectF tile(1, 1, 22, 22);
    QLinearGradient g(tile.topLeft(), tile.bottomLeft());
    g.setColorAt(0, QColor(0x3A, 0x3A, 0x40));
    g.setColorAt(1, QColor(0x11, 0x11, 0x14));
    p.setPen(QPen(QColor(255, 255, 255, 30), 0.4));
    p.setBrush(g);
    p.drawRoundedRect(tile, 5.5, 5.5);

    // Capture corner brackets
    QPen bracket(QColor(255, 255, 255, 120), 1.3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(bracket);
    p.setBrush(Qt::NoBrush);
    QPainterPath corners;
    corners.moveTo(5, 8);   corners.lineTo(5, 5);   corners.lineTo(8, 5);
    corners.moveTo(16, 5);  corners.lineTo(19, 5);  corners.lineTo(19, 8);
    corners.moveTo(19, 16); corners.lineTo(19, 19); corners.lineTo(16, 19);
    corners.moveTo(8, 19);  corners.lineTo(5, 19);  corners.lineTo(5, 16);
    p.drawPath(corners);

    // Lightning bolt
    QPainterPath bolt;
    bolt.moveTo(13.2, 4.6);
    bolt.lineTo(7.6, 13.0);
    bolt.lineTo(11.6, 13.0);
    bolt.lineTo(10.8, 19.4);
    bolt.lineTo(16.4, 11.0);
    bolt.lineTo(12.4, 11.0);
    bolt.closeSubpath();
    p.setPen(QPen(Qt::white, 0.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::white);
    p.drawPath(bolt);
    return img;
}

bool exportIcons(const QString &dir)
{
    QDir().mkpath(dir + QStringLiteral("/flashprint.iconset"));
    bool ok = true;
    for (int s : {16, 32, 128, 256, 512}) {
        ok &= appIconImage(s).save(dir + QStringLiteral("/flashprint.iconset/icon_%1x%1.png").arg(s));
        ok &= appIconImage(s * 2).save(dir + QStringLiteral("/flashprint.iconset/icon_%1x%1@2x.png").arg(s));
    }
    ok &= appIconImage(256).save(dir + QStringLiteral("/flashprint-256.png"));
    // Multi-size .ico for Windows (Qt's ICO writer stores one image per call,
    // so the largest one is written; Windows scales it down cleanly).
    QImageWriter ico(dir + QStringLiteral("/flashprint.ico"), "ico");
    ok &= ico.write(appIconImage(256));
    return ok;
}

QIcon appIcon()
{
    QIcon icon;
    for (int s : {16, 22, 24, 32, 48, 64, 128, 256})
        icon.addPixmap(QPixmap::fromImage(appIconImage(s)));
    return icon;
}

} // namespace fp
