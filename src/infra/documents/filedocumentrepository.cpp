#include "infra/documents/filedocumentrepository.h"

#include "domain/documents/storageerror.h"

#include <QDir>
#include <QFile>
#include <QImageWriter>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <functional>

namespace asuka::documents
{

namespace
{
constexpr int jpegQuality = 92;

Document readRecord(const QString &path);
QUuid parseId(const QString &text);
QDateTime parseDate(const QString &text);
QString format(const QUuid &id);
QString format(const QDateTime &date);
void writeAtomically(const QString &path, const std::function<bool(QIODevice &)> &write);
} // namespace

FileDocumentRepository::FileDocumentRepository(const QString &directory) : m_directory(directory) {}

QList<Document> FileDocumentRepository::list() const
{
    QList<Document> documents;
    const auto names = QDir(m_directory).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &name : names) {
        try {
            if (const auto document = find(QUuid::fromString(name)))
                documents.append(*document);
        } catch (const StorageError &error) {
            qWarning("%s", error.what());
        }
    }
    return documents;
}

std::optional<Document> FileDocumentRepository::find(const DocumentId &id) const
{
    if (!QFile::exists(recordPath(id)))
        return std::nullopt;
    return readRecord(recordPath(id));
}

QString FileDocumentRepository::recordPath(const DocumentId &id) const
{
    return documentDirectory(id) + "/document.json";
}

QString FileDocumentRepository::documentDirectory(const DocumentId &id) const
{
    return m_directory + "/" + format(id);
}

namespace
{
QString format(const QUuid &id) { return id.toString(QUuid::WithoutBraces); }

Document readRecord(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        throw StorageError("cannot read " + path + ": " + file.errorString());
    const QJsonObject record = QJsonDocument::fromJson(file.readAll()).object();
    try {
        QList<PageId> pages;
        for (const auto &page : record["pages"].toArray())
            pages.append(parseId(page.toString()));
        const auto status = record["status"].toString() == "finished" ? DocumentStatus::Finished
                                                                      : DocumentStatus::Scanning;
        return Document::restore(parseId(record["id"].toString()), record["title"].toString(),
                                 status, parseDate(record["created_at"].toString()),
                                 parseDate(record["updated_at"].toString()), pages);
    } catch (const std::invalid_argument &error) {
        throw StorageError("cannot read " + path + ": " + error.what());
    }
}

QUuid parseId(const QString &text)
{
    const QUuid id = QUuid::fromString(text);
    if (id.isNull())
        throw std::invalid_argument("invalid id");
    return id;
}

QDateTime parseDate(const QString &text)
{
    const QDateTime date = QDateTime::fromString(text, Qt::ISODateWithMs);
    if (!date.isValid())
        throw std::invalid_argument("invalid date");
    return date;
}
} // namespace

void FileDocumentRepository::save(const Document &document)
{
    QJsonArray pages;
    for (const PageId &page : document.pages())
        pages.append(format(page));
    const QJsonObject record{
        {"id", format(document.id())},
        {"title", document.title()},
        {"status", document.status() == DocumentStatus::Finished ? "finished" : "scanning"},
        {"created_at", format(document.createdAt())},
        {"updated_at", format(document.updatedAt())},
        {"pages", pages},
    };
    const QByteArray json = QJsonDocument(record).toJson();
    writeAtomically(recordPath(document.id()),
                    [&](QIODevice &file) { return file.write(json) == json.size(); });
}

namespace
{
QString format(const QDateTime &date) { return date.toUTC().toString(Qt::ISODateWithMs); }

void writeAtomically(const QString &path, const std::function<bool(QIODevice &)> &write)
{
    QDir().mkpath(QFileInfo(path).path());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || !write(file) || !file.commit())
        throw StorageError("cannot write " + path + ": " + file.errorString());
}
} // namespace

void FileDocumentRepository::remove(const DocumentId &id)
{
    QDir directory(documentDirectory(id));
    if (directory.exists() && !directory.removeRecursively())
        throw StorageError("cannot remove " + directory.path());
}

QImage FileDocumentRepository::pageImage(const DocumentId &id, const PageId &page) const
{
    const QImage image(pageImagePath(id, page));
    if (image.isNull())
        throw StorageError("cannot read " + pageImagePath(id, page));
    return image;
}

QString FileDocumentRepository::pageImagePath(const DocumentId &id, const PageId &page) const
{
    return documentDirectory(id) + "/pages/" + format(page) + ".jpg";
}

void FileDocumentRepository::savePageImage(const DocumentId &id, const PageId &page,
                                           const QImage &image)
{
    writeAtomically(pageImagePath(id, page), [&](QIODevice &file) {
        QImageWriter writer(&file, "jpg");
        writer.setQuality(jpegQuality);
        return writer.write(image);
    });
}

void FileDocumentRepository::removePageImage(const DocumentId &id, const PageId &page)
{
    QFile file(pageImagePath(id, page));
    if (file.exists() && !file.remove())
        throw StorageError("cannot remove " + file.fileName() + ": " + file.errorString());
}

QString FileDocumentRepository::pdfPath(const DocumentId &id) const
{
    return documentDirectory(id) + "/document.pdf";
}

} // namespace asuka::documents
