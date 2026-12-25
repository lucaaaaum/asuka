#include "ui/imageview.h"

#include <QPainter>

namespace asuka::ui
{

ImageView::ImageView(QQuickItem *parent) : QQuickPaintedItem(parent) {}

void ImageView::setImage(const QImage &image)
{
    m_image = image;
    emit imageChanged();
    update();
}

void ImageView::paint(QPainter *painter)
{
    if (m_image.isNull())
        return;
    const QSizeF fitted = QSizeF(m_image.size()).scaled(size(), Qt::KeepAspectRatio);
    const QPointF corner((width() - fitted.width()) / 2, (height() - fitted.height()) / 2);
    painter->setRenderHint(QPainter::SmoothPixmapTransform);
    painter->drawImage(QRectF(corner, fitted), m_image);
}

} // namespace asuka::ui
