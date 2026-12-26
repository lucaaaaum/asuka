#pragma once

#include <QDateTime>
#include <QList>
#include <QString>
#include <QUuid>

namespace asuka::documents
{

using DocumentId = QUuid;
using PageId = QUuid;

enum class DocumentStatus { Scanning, Finished };

class Document
{
  public:
    static constexpr qsizetype maximumTitleLength = 500;

    static Document create(const QString &title, const QDateTime &now);
    static Document restore(const DocumentId &id, const QString &title, DocumentStatus status,
                            const QDateTime &createdAt, const QDateTime &updatedAt,
                            const QList<PageId> &pages);

    const DocumentId &id() const { return m_id; }
    const QString &title() const { return m_title; }
    DocumentStatus status() const { return m_status; }
    const QDateTime &createdAt() const { return m_createdAt; }
    const QDateTime &updatedAt() const { return m_updatedAt; }
    const QList<PageId> &pages() const { return m_pages; }

    void rename(const QString &title, const QDateTime &now);
    PageId addPage(const QDateTime &now);
    PageId removeLastPage(const QDateTime &now);
    void finish(const QDateTime &now);

  private:
    Document() = default;

    DocumentId m_id;
    QString m_title;
    DocumentStatus m_status = DocumentStatus::Scanning;
    QDateTime m_createdAt;
    QDateTime m_updatedAt;
    QList<PageId> m_pages;
};

} // namespace asuka::documents
