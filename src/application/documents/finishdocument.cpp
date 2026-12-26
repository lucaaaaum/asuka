#include "application/documents/finishdocument.h"

#include "application/documents/finddocument.h"

namespace asuka::documents
{

void finishDocument(DocumentRepository &repository, const PdfWriter &pdfWriter,
                    const DocumentId &id, const QDateTime &now, const FinishProgress &progress)
{
    Document document = requireDocument(repository, id);
    document.finish(now);

    const QList<PageId> &pages = document.pages();
    pdfWriter.write(repository.pdfPath(id), document.title(), pages.size(), [&](qsizetype index) {
        progress(index + 1, pages.size());
        return repository.pageImage(id, pages.at(index));
    });
    repository.save(document);
}

} // namespace asuka::documents
