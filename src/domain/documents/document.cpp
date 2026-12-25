#include "domain/documents/document.h"

#include <stdexcept>

namespace asuka::documents
{

namespace
{
QString validTitle(const QString &title);
void requirePages(const QList<PageId> &pages);
} // namespace

Document Document::create(const QString &title, const QDateTime &now)
{
    return restore(QUuid::createUuid(), title, DocumentStatus::Scanning, now, now, {});
}

Document Document::restore(const DocumentId &id, const QString &title, DocumentStatus status,
                           const QDateTime &createdAt, const QDateTime &updatedAt,
                           const QList<PageId> &pages)
{
    Document document;
    document.m_id = id;
    document.m_title = validTitle(title);
    document.m_status = status;
    document.m_createdAt = createdAt.toUTC();
    document.m_updatedAt = updatedAt.toUTC();
    document.m_pages = pages;
    return document;
}

namespace
{
QString validTitle(const QString &title)
{
    const QString trimmed = title.trimmed();
    if (trimmed.isEmpty() || trimmed.size() > Document::maximumTitleLength)
        throw std::invalid_argument("a title has from 1 to 500 characters");
    return trimmed;
}
} // namespace

void Document::rename(const QString &title, const QDateTime &now)
{
    m_title = validTitle(title);
    m_updatedAt = now.toUTC();
}

PageId Document::addPage(const QDateTime &now)
{
    m_pages.append(QUuid::createUuid());
    m_status = DocumentStatus::Scanning;
    m_updatedAt = now.toUTC();
    return m_pages.last();
}

PageId Document::removeLastPage(const QDateTime &now)
{
    requirePages(m_pages);
    m_status = DocumentStatus::Scanning;
    m_updatedAt = now.toUTC();
    return m_pages.takeLast();
}

namespace
{
void requirePages(const QList<PageId> &pages)
{
    if (pages.isEmpty())
        throw std::logic_error("the document has no pages");
}
} // namespace

void Document::finish(const QDateTime &now)
{
    requirePages(m_pages);
    m_status = DocumentStatus::Finished;
    m_updatedAt = now.toUTC();
}

} // namespace asuka::documents
