#pragma once

#include "domain/documents/pdfwriter.h"

namespace asuka::documents
{

class QtPdfWriter : public PdfWriter
{
  public:
    void write(const QString &path, const QString &title, qsizetype pageCount,
               const std::function<QImage(qsizetype)> &pageAt) const override;
};

} // namespace asuka::documents
