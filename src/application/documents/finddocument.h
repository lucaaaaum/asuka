#pragma once

#include "domain/documents/documentrepository.h"

namespace asuka::documents
{

/// Throws a StorageError when there is no such document.
Document requireDocument(const DocumentRepository &repository, const DocumentId &id);

} // namespace asuka::documents
