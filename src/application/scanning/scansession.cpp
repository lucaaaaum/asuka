#include "application/scanning/scansession.h"

#include <utility>

namespace asuka::scanning
{

ScanSession::ScanSession(documents::DocumentRepository &repository, const PageImaging &imaging,
                         TextReader *textReader, std::function<QDateTime()> now,
                         documents::Document document)
    : m_repository(repository), m_imaging(imaging), m_textReader(textReader), m_now(std::move(now)),
      m_document(std::move(document))
{
    recallLastPage();
}

void ScanSession::recallLastPage()
{
    m_last.reset();
    if (m_document.pages().isEmpty())
        return;
    const QImage image = m_repository.pageImage(m_document.id(), m_document.pages().last());
    m_last = ScannedPage{image, PageFingerprint::of(image), std::nullopt};
}

ScanObservation ScanSession::observe(const QImage &frame, std::chrono::milliseconds at,
                                     const QRectF &area)
{
    ScanObservation observation;
    if (const auto found = m_imaging.findPage(frame, area)) {
        observation.outline = found->outline;
        observation.preview = m_imaging.flattenSmall(frame, found->outline, previewSide);
        const auto fingerprint = PageFingerprint::of(observation.preview);
        observation.phase =
            m_tracker.see({found->outline, PageLook::of(observation.preview), fingerprint, at});
        keepSharpest(frame, *found);
        if (observation.phase == ScanPhase::Settled) {
            ScannedPage candidate{m_imaging.flatten(m_sharpest->frame, m_sharpest->found.outline),
                                  fingerprint, std::nullopt};
            if (!isLastPage(candidate)) {
                store(candidate);
                m_last = std::move(candidate);
                observation.pageAdded = true;
            }
            m_sharpest.reset();
            m_tracker.markScanned(fingerprint);
            observation.phase = ScanPhase::Scanned;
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

// In doubt it is another page: the user sees a repeated one and deletes it, but
// may only miss a skipped one once the book is closed.
bool ScanSession::isLastPage(ScannedPage &candidate)
{
    if (!m_last)
        return false;
    if (m_textReader && textOf(candidate).isReadable() && textOf(*m_last).isReadable()) {
        if (candidate.text->isSurelySamePageAs(*m_last->text))
            return true;
        if (candidate.text->isSurelyAnotherPageThan(*m_last->text))
            return false;
    }
    return candidate.fingerprint.isSurelySamePageAs(m_last->fingerprint);
}

const PageText &ScanSession::textOf(ScannedPage &page)
{
    if (!page.text)
        page.text = PageText::of(m_textReader->read(page.image));
    return *page.text;
}

void ScanSession::store(const ScannedPage &page)
{
    documents::Document document = m_document;
    const documents::PageId id = document.addPage(m_now());
    m_repository.savePageImage(document.id(), id, page.image);
    m_repository.save(document);
    m_document = document;
}

void ScanSession::discardLastPage()
{
    documents::Document document = m_document;
    const documents::PageId page = document.removeLastPage(m_now());
    m_repository.save(document);
    m_document = document;
    m_repository.removePageImage(m_document.id(), page);
    recallLastPage();
    m_tracker.forgetScanned();
}

} // namespace asuka::scanning
