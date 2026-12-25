#pragma once

#include "domain/documents/documentrepository.h"

namespace asuka::documents
{

void renameDocument(DocumentRepository &repository, const DocumentId &id, const QString &title,
                    const QDateTime &now);

}
