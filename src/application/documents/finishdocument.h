#pragma once

#include "domain/documents/documentrepository.h"
#include "domain/documents/pdfwriter.h"

namespace asuka::documents
{

using FinishProgress = std::function<void(qsizetype page, qsizetype pageCount)>;

void finishDocument(DocumentRepository &repository, const PdfWriter &pdfWriter,
                    const DocumentId &id, const QDateTime &now, const FinishProgress &progress);

} // namespace asuka::documents
