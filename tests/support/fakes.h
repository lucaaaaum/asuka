#pragma once

#include "domain/documents/documentrepository.h"
#include "domain/documents/pdfwriter.h"
#include "domain/documents/storageerror.h"
#include "domain/scanning/pageimaging.h"
#include "domain/scanning/scansettings.h"
#include "domain/scanning/textreader.h"

#include <QHash>
#include <QMutex>

namespace asuka::fakes
{

class MemoryRepository : public documents::DocumentRepository
{
  public:
    bool failing = false;

    QList<documents::Document> list() const override
    {
        const QMutexLocker lock(&m_mutex);
        return m_documents.values();
    }
    std::optional<documents::Document> find(const documents::DocumentId &id) const override
    {
        const QMutexLocker lock(&m_mutex);
        const auto found = m_documents.constFind(id);
        return found == m_documents.cend() ? std::nullopt : std::optional(*found);
    }
    void save(const documents::Document &document) override
    {
        const QMutexLocker lock(&m_mutex);
        requireSpace();
        m_documents.insert(document.id(), document);
    }
    void remove(const documents::DocumentId &id) override
    {
        const QMutexLocker lock(&m_mutex);
        m_documents.remove(id);
    }
    QImage pageImage(const documents::DocumentId &, const documents::PageId &page) const override
    {
        const QMutexLocker lock(&m_mutex);
        return m_images.value(page);
    }
    void savePageImage(const documents::DocumentId &, const documents::PageId &page,
                       const QImage &image) override
    {
        const QMutexLocker lock(&m_mutex);
        requireSpace();
        m_images.insert(page, image);
    }
    void removePageImage(const documents::DocumentId &, const documents::PageId &page) override
    {
        const QMutexLocker lock(&m_mutex);
        m_images.remove(page);
    }
    QString pageImagePath(const documents::DocumentId &, const documents::PageId &) const override
    {
        return {};
    }
    QString pdfPath(const documents::DocumentId &id) const override { return id.toString(); }

    qsizetype imageCount() const { return m_images.size(); }

  private:
    void requireSpace() const
    {
        if (failing)
            throw documents::StorageError("the disk is full");
    }

    mutable QMutex m_mutex;
    QHash<documents::DocumentId, documents::Document> m_documents;
    QHash<documents::PageId, QImage> m_images;
};

/// Takes the whole frame for the page, and a null frame for none.
class WholeFrameImaging : public scanning::PageImaging
{
  public:
    mutable double sharpness = 1;
    mutable QRectF searchedArea;

    std::optional<scanning::FoundPage> findPage(const QImage &frame,
                                                const QRectF &area) const override
    {
        searchedArea = area;
        if (frame.isNull())
            return std::nullopt;
        return scanning::FoundPage{{{QPointF(0, 0), {1, 0}, {1, 1}, {0, 1}}}, sharpness};
    }
    QImage flatten(const QImage &frame, const scanning::PageOutline &) const override
    {
        return frame;
    }
    QImage flattenSmall(const QImage &frame, const scanning::PageOutline &, int) const override
    {
        return frame;
    }
};

class MemoryPdfWriter : public documents::PdfWriter
{
  public:
    mutable QString title;
    mutable QList<QImage> pages;
    bool failing = false;

    void write(const QString &, const QString &newTitle, qsizetype pageCount,
               const std::function<QImage(qsizetype)> &pageAt) const override
    {
        if (failing)
            throw documents::StorageError("the disk is full");
        title = newTitle;
        for (qsizetype index = 0; index < pageCount; ++index)
            pages.append(pageAt(index));
    }
};

/// Reads what each image is said to hold.
class ScriptedTextReader : public scanning::TextReader
{
  public:
    bool available = true;
    std::function<QString(const QImage &)> script = [](const QImage &) { return QString(); };
    int readings = 0;

    bool isAvailable() const override { return available; }
    QString read(const QImage &page) override
    {
        ++readings;
        return script(page);
    }
};

class MemorySettingsRepository : public scanning::ScanSettingsRepository
{
  public:
    scanning::ScanSettings settings;

    scanning::ScanSettings load() const override { return settings; }
    void save(const scanning::ScanSettings &newSettings) override { settings = newSettings; }
};

} // namespace asuka::fakes
