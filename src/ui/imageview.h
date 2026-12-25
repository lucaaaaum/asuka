#pragma once

#include <QImage>
#include <QQuickPaintedItem>

namespace asuka::ui
{

class ImageView : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QImage image READ image WRITE setImage NOTIFY imageChanged)

  public:
    explicit ImageView(QQuickItem *parent = nullptr);

    QImage image() const { return m_image; }
    void setImage(const QImage &image);

    void paint(QPainter *painter) override;

  signals:
    void imageChanged();

  private:
    QImage m_image;
};

} // namespace asuka::ui
