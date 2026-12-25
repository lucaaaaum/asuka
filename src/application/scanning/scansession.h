#pragma once

#include "domain/documents/documentrepository.h"
#include "domain/scanning/pageimaging.h"
#include "domain/scanning/pagetracker.h"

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

    ScanSession(documents::DocumentRepository &repository, const PageImaging &imaging,
                std::function<QDateTime()> now, documents::Document document);

    const documents::Document &document() const { return m_document; }

    ScanObservation observe(const QImage &frame, std::chrono::milliseconds at);
    void discardLastPage();

  private:
    void keepSharpest(const QImage &frame, const FoundPage &found);
    void storePage();
    void rememberLastPage();

    struct Candidate {
        QImage frame;
        FoundPage found;
    };

    documents::DocumentRepository &m_repository;
    const PageImaging &m_imaging;
    std::function<QDateTime()> m_now;
    documents::Document m_document;
    PageTracker m_tracker;
    std::optional<Candidate> m_sharpest;
};

} // namespace asuka::scanning
