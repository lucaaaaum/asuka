#pragma once

#include <QImage>
#include <QString>
#include <functional>

namespace asuka::documents
{

class PdfWriter
{
  public:
    virtual ~PdfWriter() = default;

    /// Asks for one page at a time, so a long book never sits whole in memory.
    virtual void write(const QString &path, const QString &title, qsizetype pageCount,
                       const std::function<QImage(qsizetype)> &pageAt) const = 0;
};

} // namespace asuka::documents
