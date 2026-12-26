#include "ui/scanner.h"

#include "application/documents/finddocument.h"
#include "application/documents/finishdocument.h"

#include <QtConcurrentRun>
#include <exception>
#include <functional>

namespace asuka::ui
{

using documents::Document;
using scanning::ScanObservation;
using scanning::ScanPhase;
using scanning::ScanSession;

namespace
{
struct Failure {
    QString reason;
};

/// What the work threw, if anything, since an exception must not leave its thread.
std::optional<Failure> attempt(const std::function<void()> &work)
{
    try {
        work();
        return std::nullopt;
    } catch (const std::exception &error) {
        return Failure{QString::fromUtf8(error.what())};
    }
}
} // namespace

Scanner::Scanner(documents::DocumentRepository &repository, const scanning::PageImaging &imaging,
                 const documents::PdfWriter &pdfWriter, scanning::TextReader &textReader,
                 const Settings &settings, QObject *parent)
    : QObject(parent), m_repository(repository), m_imaging(imaging), m_pdfWriter(pdfWriter),
      m_textReader(textReader), m_settings(settings)
{
    m_worker.setMaxThreadCount(1);
    m_clock.start();
}

Scanner::~Scanner() { m_worker.waitForDone(); }

void Scanner::setVideoSink(QVideoSink *sink)
{
    if (m_videoSink == sink)
        return;
    if (m_videoSink)
        m_videoSink->disconnect(this);
    m_videoSink = sink;
    if (sink)
        connect(sink, &QVideoSink::videoFrameChanged, this, &Scanner::observe);
    emit videoSinkChanged();
}

void Scanner::observe(const QVideoFrame &frame)
{
    if (!m_session || m_observing || m_paused || m_finishing || !frame.isValid())
        return;
    m_observing = true;

    struct Outcome {
        ScanObservation observation;
        std::optional<Failure> failure;
    };
    const std::chrono::milliseconds at(m_clock.elapsed());
    QtConcurrent::run(&m_worker, [session = m_session, frame, at, area = m_settings.area()] {
        Outcome outcome;
        outcome.failure =
            attempt([&] { outcome.observation = session->observe(frame.toImage(), at, area); });
        return outcome;
    }).then(this, [this, session = m_session](const Outcome &outcome) {
        m_observing = false;
        if (session != m_session)
            return;
        if (outcome.failure) {
            stop();
            emit failed(outcome.failure->reason);
            return;
        }
        show(outcome.observation);
    });
}

void Scanner::show(const ScanObservation &observation)
{
    switch (observation.phase) {
    case ScanPhase::Searching:
        m_phase = Searching;
        break;
    case ScanPhase::Steadying:
    case ScanPhase::Settled:
        m_phase = Steadying;
        break;
    case ScanPhase::Scanned:
        m_phase = Scanned;
        break;
    }
    m_outline.clear();
    if (observation.outline)
        m_outline.assign(observation.outline->corners.begin(), observation.outline->corners.end());
    if (!observation.preview.isNull() || m_phase == Searching)
        m_preview = observation.preview;
    m_pageCount = static_cast<int>(observation.pageCount);
    emit observed();
    if (observation.pageAdded)
        emit pageAdded(m_pageCount);
}

void Scanner::startNew(const QString &title)
{
    if (const auto failure =
            attempt([&] { start(Document::create(title, QDateTime::currentDateTimeUtc())); }))
        emit failed(failure->reason);
}

void Scanner::start(const Document &document)
{
    setPaused(false);
    m_session = std::make_shared<ScanSession>(
        m_repository, m_imaging, m_settings.comparesText() ? &m_textReader : nullptr,
        [] { return QDateTime::currentDateTimeUtc(); }, document);
    show({.phase = ScanPhase::Searching,
          .outline = std::nullopt,
          .preview = {},
          .pageCount = document.pages().size(),
          .pageAdded = false});
}

void Scanner::setPaused(bool paused)
{
    if (m_paused == paused)
        return;
    m_paused = paused;
    emit pausedChanged();
}

void Scanner::resume(const QString &documentId)
{
    m_worker.waitForDone();
    if (const auto failure = attempt([&] {
            start(documents::requireDocument(m_repository, QUuid::fromString(documentId)));
        }))
        emit failed(failure->reason);
}

void Scanner::stop()
{
    m_session.reset();
    // A page still being stored must be in the library the user goes back to.
    m_worker.waitForDone();
}

void Scanner::discardLastPage()
{
    if (!m_session || m_finishing || m_pageCount == 0)
        return;
    QtConcurrent::run(&m_worker, [session = m_session] {
        return attempt([&] {
            if (!session->document().pages().isEmpty())
                session->discardLastPage();
        });
    }).then(this, [this](const std::optional<Failure> &failure) {
        if (failure)
            emit failed(failure->reason);
    });
}

void Scanner::finish()
{
    if (!m_session || m_finishing || m_pageCount == 0)
        return;
    setFinishedPages(0);
    setFinishing(true);
    const auto progress = [this](qsizetype page, qsizetype) {
        QMetaObject::invokeMethod(this, [this, page] { setFinishedPages(static_cast<int>(page)); });
    };
    QtConcurrent::run(&m_worker, [this, session = m_session, progress] {
        return attempt([&] {
            documents::finishDocument(m_repository, m_pdfWriter, session->document().id(),
                                      QDateTime::currentDateTimeUtc(), progress);
        });
    }).then(this, [this, session = m_session](const std::optional<Failure> &failure) {
        setFinishing(false);
        if (failure) {
            emit failed(failure->reason);
            return;
        }
        m_session.reset();
        emit finished(session->document().id().toString(QUuid::WithoutBraces));
    });
}

void Scanner::setFinishedPages(int pages)
{
    m_finishedPages = pages;
    emit finishedPagesChanged();
}

void Scanner::setFinishing(bool finishing)
{
    m_finishing = finishing;
    emit finishingChanged();
}

} // namespace asuka::ui
