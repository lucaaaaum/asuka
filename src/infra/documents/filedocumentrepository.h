#pragma once

#include "domain/documents/documentrepository.h"

namespace asuka::documents
{

class FileDocumentRepository : public DocumentRepository
{
  public:
    explicit FileDocumentRepository(const QString &directory);

    QList<Document> list() const override;
    std::optional<Document> find(const DocumentId &id) const override;
    void save(const Document &document) override;
    void remove(const DocumentId &id) override;

    QImage pageImage(const DocumentId &id, const PageId &page) const override;
    void savePageImage(const DocumentId &id, const PageId &page, const QImage &image) override;
    void removePageImage(const DocumentId &id, const PageId &page) override;

    QString pageImagePath(const DocumentId &id, const PageId &page) const override;
    QString pdfPath(const DocumentId &id) const override;

  private:
    QString documentDirectory(const DocumentId &id) const;
    QString recordPath(const DocumentId &id) const;

    QString m_directory;
};

} // namespace asuka::documents
