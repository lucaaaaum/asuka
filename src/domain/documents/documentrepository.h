#pragma once

#include "domain/documents/document.h"

#include <QImage>
#include <optional>

namespace asuka::documents
{

/// Called from more than one thread. Every failure to read or write is a StorageError.
class DocumentRepository
{
  public:
    virtual ~DocumentRepository() = default;

    virtual QList<Document> list() const = 0;
    virtual std::optional<Document> find(const DocumentId &id) const = 0;
    virtual void save(const Document &document) = 0;
    virtual void remove(const DocumentId &id) = 0;

    virtual QImage pageImage(const DocumentId &id, const PageId &page) const = 0;
    virtual void savePageImage(const DocumentId &id, const PageId &page, const QImage &image) = 0;
    virtual void removePageImage(const DocumentId &id, const PageId &page) = 0;

    virtual QString pageImagePath(const DocumentId &id, const PageId &page) const = 0;
    virtual QString pdfPath(const DocumentId &id) const = 0;
};

} // namespace asuka::documents
