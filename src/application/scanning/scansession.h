#pragma once

#include "domain/documents/documentrepository.h"
#include "domain/scanning/pageimaging.h"
#include "domain/scanning/pagetext.h"
#include "domain/scanning/pagetracker.h"
#include "domain/scanning/scanarea.h"
#include "domain/scanning/textreader.h"

#include <functional>

namespace asuka::scanning
{

struct ScanObservation {
    ScanPhase phase = ScanPhase::Searching;
    std::optional<PageOutline> outline;
    QImage preview;
    qsizetype pageCount = 0;
    bool pageAdded = false;
};

class ScanSession
{
  public:
    static constexpr int previewSide = 640;

    /// Without a text reader, pages are told apart by their looks alone.
    ScanSession(documents::DocumentRepository &repository, const PageImaging &imaging,
                TextReader *textReader, std::function<QDateTime()> now,
                documents::Document document);

    const documents::Document &document() const { return m_document; }

    ScanObservation observe(const QImage &frame, std::chrono::milliseconds at,
                            const QRectF &area = wholeFrame);
    void discardLastPage();

  private:
    struct Candidate {
        QImage frame;
        FoundPage found;
    };
    struct ScannedPage {
        QImage image;
        PageFingerprint fingerprint;
        std::optional<PageText> text;
    };

    void recallLastPage();
    void keepSharpest(const QImage &frame, const FoundPage &found);
    bool isLastPage(ScannedPage &candidate);
    const PageText &textOf(ScannedPage &page);
    void store(const ScannedPage &page);

    documents::DocumentRepository &m_repository;
    const PageImaging &m_imaging;
    TextReader *m_textReader;
    std::function<QDateTime()> m_now;
    documents::Document m_document;
    PageTracker m_tracker;
    std::optional<Candidate> m_sharpest;
    std::optional<ScannedPage> m_last;
};

} // namespace asuka::scanning
