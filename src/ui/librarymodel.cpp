#include "ui/librarymodel.h"

#include "application/documents/renamedocument.h"

#include <algorithm>
#include <exception>

namespace asuka::ui
{

using documents::Document;

LibraryModel::LibraryModel(documents::DocumentRepository &repository, QObject *parent)
    : QAbstractListModel(parent), m_repository(repository)
{
    refresh();
}

void LibraryModel::refresh()
{
    beginResetModel();
    m_documents = m_repository.list();
    std::sort(m_documents.begin(), m_documents.end(),
              [](const Document &a, const Document &b) { return a.updatedAt() > b.updatedAt(); });
    endResetModel();
    emit countChanged();
}

int LibraryModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant LibraryModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid))
        return {};
    const Document &document = m_documents.at(index.row());
    switch (role) {
    case DocumentIdRole:
        return document.id().toString(QUuid::WithoutBraces);
    case TitleRole:
        return document.title();
    case PageCountRole:
        return document.pages().size();
    case FinishedRole:
        return document.status() == documents::DocumentStatus::Finished;
    case CoverRole:
        return document.pages().isEmpty() ? QUrl()
                                          : QUrl::fromLocalFile(m_repository.pageImagePath(
                                                document.id(), document.pages().first()));
    default:
        return {};
    }
}

QHash<int, QByteArray> LibraryModel::roleNames() const
{
    return {{DocumentIdRole, "documentId"},
            {TitleRole, "title"},
            {PageCountRole, "pageCount"},
            {FinishedRole, "finished"},
            {CoverRole, "cover"}};
}

void LibraryModel::rename(const QString &documentId, const QString &title)
{
    try {
        documents::renameDocument(m_repository, QUuid::fromString(documentId), title,
                                  QDateTime::currentDateTimeUtc());
    } catch (const std::exception &error) {
        emit failed(QString::fromUtf8(error.what()));
    }
    refresh();
}

void LibraryModel::remove(const QString &documentId)
{
    try {
        m_repository.remove(QUuid::fromString(documentId));
    } catch (const std::exception &error) {
        emit failed(QString::fromUtf8(error.what()));
    }
    refresh();
}

QString LibraryModel::titleOf(const QString &documentId) const
{
    const Document *document = documentWith(documentId);
    return document ? document->title() : QString();
}

const Document *LibraryModel::documentWith(const QString &documentId) const
{
    const QUuid id = QUuid::fromString(documentId);
    const auto found = std::find_if(m_documents.cbegin(), m_documents.cend(),
                                    [&](const Document &document) { return document.id() == id; });
    return found == m_documents.cend() ? nullptr : &*found;
}

QList<QUrl> LibraryModel::pagesOf(const QString &documentId) const
{
    QList<QUrl> pages;
    if (const Document *document = documentWith(documentId)) {
        for (const auto &page : document->pages())
            pages.append(QUrl::fromLocalFile(m_repository.pageImagePath(document->id(), page)));
    }
    return pages;
}

QUrl LibraryModel::pdfOf(const QString &documentId) const
{
    return QUrl::fromLocalFile(m_repository.pdfPath(QUuid::fromString(documentId)));
}

} // namespace asuka::ui
