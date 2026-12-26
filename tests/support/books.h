#pragma once

#include <QImage>
#include <QPainter>
#include <QPolygonF>
#include <QRandomGenerator>
#include <QTransform>
#include <array>

namespace asuka::books
{

/// From "Dom Casmurro", by Machado de Assis (1899), in the public domain.
inline const std::array<QString, 2> domCasmurro{
    QStringLiteral(
        "Uma noite destas, vindo da cidade para o Engenho Novo, encontrei no trem da Central um "
        "rapaz aqui do bairro, que eu conheço de vista e de chapéu. Cumprimentou-me, sentou-se ao "
        "pé de mim, falou da lua e dos ministros, e acabou recitando-me versos. A viagem era "
        "curta, e os versos pode ser que não fossem inteiramente maus."),
    QStringLiteral(
        "Agora que expliquei o título, passo a escrever o livro. Antes disso, porém, digamos os "
        "motivos que me põem a pena na mão. Vivo só, com um criado. A casa em que moro é própria; "
        "fi-la construir de propósito, levado de um desejo tão particular que me vexa "
        "imprimi-lo, mas vá lá."),
};

inline QImage printed(const QString &text, const QSize &size = {1000, 1300})
{
    QImage image(size, QImage::Format_RGB888);
    image.fill(QColor(245, 240, 228));
    QPainter painter(&image);
    QFont font("DejaVu Serif");
    font.setPixelSize(size.height() / 40);
    painter.setFont(font);
    painter.drawText(image.rect().marginsRemoved({100, 130, 100, 130}), Qt::TextWordWrap, text);
    return image;
}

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

/// An open book, blank but for a few lines on the left page, which tell one number from another.
inline QImage nearlyBlankSpread(int number)
{
    QImage image(880, 610, QImage::Format_RGB888);
    image.fill(QColor(245, 240, 228));
    QPainter painter(&image);
    painter.drawImage(QRect(60, 90 + number * 110, 330, 60), page(number), QRect(0, 100, 600, 110));
    QLinearGradient fold(400, 0, 480, 0);
    fold.setColorAt(0, Qt::transparent);
    fold.setColorAt(0.5, QColor(30, 25, 20));
    fold.setColorAt(1, Qt::transparent);
    painter.fillRect(400, 0, 80, 610, fold);
    return image;
}

/// The page while a hand turns it.
inline QImage withHand(QImage page)
{
    QPainter painter(&page);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(150, 105, 80));
    painter.drawEllipse(
        QRectF(page.width() * 0.5, page.height() * 0.4, page.width() * 0.6, page.height() * 0.5));
    return page;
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
