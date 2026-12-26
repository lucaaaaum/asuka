#include "application/documents/finddocument.h"

#include "domain/documents/storageerror.h"

namespace asuka::documents
{

Document requireDocument(const DocumentRepository &repository, const DocumentId &id)
{
    if (auto document = repository.find(id))
        return *document;
    throw StorageError("document not found: " + id.toString(QUuid::WithoutBraces));
}

} // namespace asuka::documents
