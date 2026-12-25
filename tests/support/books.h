#pragma once

#include <QImage>
#include <QPainter>
#include <QPolygonF>
#include <QRandomGenerator>
#include <QTransform>

namespace asuka::books
{

/// A page of made-up text, always the same for the same number.
inline QImage page(int number, const QSize &size = {600, 800})
{
    QImage image(size, QImage::Format_RGB888);
    image.fill(QColor(245, 240, 228));
    QPainter painter(&image);
    QRandomGenerator random(static_cast<quint32>(number));
    const int line = size.height() / 32;
    for (int y = line * 3; y < size.height() - line * 3; y += line) {
        const int end = random.bounded(100) < 20 ? random.bounded(size.width() / 4, size.width())
                                                 : size.width();
        for (int x = size.width() / 10; x < end - size.width() / 10;) {
            const int word = random.bounded(line / 2, line * 4);
            const int width = std::min(word, end - size.width() / 10 - x);
            painter.fillRect(x, y, width, line / 2, QColor(40, 35, 30));
            x += word + line / 2;
        }
    }
    return image;
}

inline const QPolygonF tilted{{330, 90}, {930, 130}, {970, 660}, {280, 620}};

inline QImage onTable(const QImage &page, const QPolygonF &corners = tilted,
                      const QSize &size = {1280, 720})
{
    QImage frame(size, QImage::Format_RGB888);
    frame.fill(QColor(70, 50, 40));
    QTransform transform;
    QTransform::quadToQuad(QPolygonF(QList<QPointF>{{0, 0},
                                                    {double(page.width()), 0},
                                                    {double(page.width()), double(page.height())},
                                                    {0, double(page.height())}}),
                           corners, transform);
    QPainter painter(&frame);
    painter.setRenderHints(QPainter::SmoothPixmapTransform | QPainter::Antialiasing);
    painter.setTransform(transform);
    painter.drawImage(0, 0, page);
    return frame;
}

} // namespace asuka::books
