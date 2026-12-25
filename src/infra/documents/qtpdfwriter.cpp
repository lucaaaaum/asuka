#include "infra/documents/qtpdfwriter.h"

#include "domain/documents/storageerror.h"

#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>
#include <QSaveFile>

namespace asuka::documents
{

namespace
{
QPageSize pageSizeFor(const QImage &image);
}

void QtPdfWriter::write(const QString &path, const QString &title, qsizetype pageCount,
                        const std::function<QImage(qsizetype)> &pageAt) const
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        throw StorageError("cannot write " + path + ": " + file.errorString());

    QPdfWriter writer(&file);
    writer.setTitle(title);
    writer.setCreator("asuka");
    writer.setPageMargins({});
    QPainter painter;
    for (qsizetype index = 0; index < pageCount; ++index) {
        const QImage image = pageAt(index);
        writer.setPageSize(pageSizeFor(image));
        if (index == 0 ? !painter.begin(&writer) : !writer.newPage())
            throw StorageError("cannot write " + path);
        painter.drawImage(QRectF(0, 0, writer.width(), writer.height()), image);
    }
    painter.end();
    if (!file.commit())
        throw StorageError("cannot write " + path + ": " + file.errorString());
}

namespace
{
// A photograph does not tell the size of the paper, so every page is as tall as A4.
QPageSize pageSizeFor(const QImage &image)
{
    const double height = QPageSize::size(QPageSize::A4, QPageSize::Point).height();
    const double width = height * image.width() / image.height();
    return QPageSize(QSizeF(width, height), QPageSize::Point, {}, QPageSize::ExactMatch);
}
} // namespace

} // namespace asuka::documents
