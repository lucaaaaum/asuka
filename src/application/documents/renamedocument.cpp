#include "application/documents/renamedocument.h"

#include "application/documents/finddocument.h"

namespace asuka::documents
{

void renameDocument(DocumentRepository &repository, const DocumentId &id, const QString &title,
                    const QDateTime &now)
{
    Document document = requireDocument(repository, id);
    document.rename(title, now);
    repository.save(document);
}

} // namespace asuka::documents
