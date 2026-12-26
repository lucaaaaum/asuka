#pragma once

#include "domain/documents/documentrepository.h"

#include <QAbstractListModel>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

namespace asuka::ui
{

class LibraryModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("main creates it, with the repository")
    Q_PROPERTY(int count READ count NOTIFY countChanged)

  public:
    enum Role { DocumentIdRole = Qt::UserRole, TitleRole, PageCountRole, FinishedRole, CoverRole };

    explicit LibraryModel(documents::DocumentRepository &repository, QObject *parent = nullptr);

    int count() const { return static_cast<int>(m_documents.size()); }
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void rename(const QString &documentId, const QString &title);
    Q_INVOKABLE void remove(const QString &documentId);

    Q_INVOKABLE QString titleOf(const QString &documentId) const;
    Q_INVOKABLE QList<QUrl> pagesOf(const QString &documentId) const;
    Q_INVOKABLE QUrl pdfOf(const QString &documentId) const;

  signals:
    void countChanged();
    void failed(const QString &reason);

  private:
    const documents::Document *documentWith(const QString &documentId) const;

    documents::DocumentRepository &m_repository;
    QList<documents::Document> m_documents;
};

} // namespace asuka::ui
