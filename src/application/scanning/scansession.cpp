#include "application/scanning/scansession.h"

#include <utility>

namespace asuka::scanning
{

ScanSession::ScanSession(documents::DocumentRepository &repository, const PageImaging &imaging,
                         std::function<QDateTime()> now, documents::Document document)
    : m_repository(repository), m_imaging(imaging), m_now(std::move(now)),
      m_document(std::move(document))
{
    rememberLastPage();
}

void ScanSession::rememberLastPage()
{
    if (m_document.pages().isEmpty()) {
        m_tracker.setLastScanned(std::nullopt);
        return;
    }
    const QImage last = m_repository.pageImage(m_document.id(), m_document.pages().last());
    m_tracker.setLastScanned(PageFingerprint::of(last));
}

ScanObservation ScanSession::observe(const QImage &frame, std::chrono::milliseconds at)
{
    ScanObservation observation;
    if (const auto found = m_imaging.findPage(frame)) {
        observation.outline = found->outline;
        observation.preview = m_imaging.flattenSmall(frame, found->outline, previewSide);
        const auto fingerprint = PageFingerprint::of(observation.preview);
        observation.phase = m_tracker.see({found->outline, fingerprint, at});
        keepSharpest(frame, *found);
        if (observation.phase == ScanPhase::Ready) {
            storePage();
            m_tracker.setLastScanned(fingerprint);
            observation.phase = ScanPhase::Scanned;
            observation.pageAdded = true;
        }
    } else {
        observation.phase = m_tracker.seeNothing(at);
    }
    observation.pageCount = m_document.pages().size();
    return observation;
}

void ScanSession::keepSharpest(const QImage &frame, const FoundPage &found)
{
    if (!m_sharpest || m_tracker.hasJustMoved() || found.sharpness > m_sharpest->found.sharpness)
        m_sharpest = Candidate{frame, found};
}

void ScanSession::storePage()
{
    const QImage image = m_imaging.flatten(m_sharpest->frame, m_sharpest->found.outline);
    documents::Document document = m_document;
    const documents::PageId page = document.addPage(m_now());
    m_repository.savePageImage(document.id(), page, image);
    m_repository.save(document);
    m_document = document;
    m_sharpest.reset();
}

void ScanSession::discardLastPage()
{
    documents::Document document = m_document;
    const documents::PageId page = document.removeLastPage(m_now());
    m_repository.save(document);
    m_document = document;
    m_repository.removePageImage(m_document.id(), page);
    rememberLastPage();
}

} // namespace asuka::scanning
