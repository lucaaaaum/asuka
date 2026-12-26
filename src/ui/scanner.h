#pragma once

#include "application/scanning/scansession.h"
#include "domain/documents/pdfwriter.h"
#include "ui/settings.h"

#include <QElapsedTimer>
#include <QObject>
#include <QPointF>
#include <QPointer>
#include <QThreadPool>
#include <QVideoFrame>
#include <QVideoSink>
#include <QtQml/qqmlregistration.h>
#include <memory>

namespace asuka::ui
{

class Scanner : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("main creates it, with the implementations")
    Q_PROPERTY(QVideoSink *videoSink READ videoSink WRITE setVideoSink NOTIFY videoSinkChanged)
    Q_PROPERTY(Phase phase READ phase NOTIFY observed)
    Q_PROPERTY(QList<QPointF> outline READ outline NOTIFY observed)
    Q_PROPERTY(QImage preview READ preview NOTIFY observed)
    Q_PROPERTY(int pageCount READ pageCount NOTIFY observed)
    Q_PROPERTY(bool paused READ paused WRITE setPaused NOTIFY pausedChanged)
    Q_PROPERTY(bool finishing READ finishing NOTIFY finishingChanged)
    Q_PROPERTY(int finishedPages READ finishedPages NOTIFY finishedPagesChanged)

  public:
    enum Phase { Searching, Steadying, Scanned };
    Q_ENUM(Phase)

    Scanner(documents::DocumentRepository &repository, const scanning::PageImaging &imaging,
            const documents::PdfWriter &pdfWriter, scanning::TextReader &textReader,
            const Settings &settings, QObject *parent = nullptr);
    ~Scanner() override;

    QVideoSink *videoSink() const { return m_videoSink; }
    void setVideoSink(QVideoSink *sink);
    Phase phase() const { return m_phase; }
    QList<QPointF> outline() const { return m_outline; }
    QImage preview() const { return m_preview; }
    int pageCount() const { return m_pageCount; }
    bool paused() const { return m_paused; }
    void setPaused(bool paused);
    bool finishing() const { return m_finishing; }
    int finishedPages() const { return m_finishedPages; }

    Q_INVOKABLE void startNew(const QString &title);
    Q_INVOKABLE void resume(const QString &documentId);
    Q_INVOKABLE void stop();
    Q_INVOKABLE void discardLastPage();
    Q_INVOKABLE void finish();

  signals:
    void videoSinkChanged();
    void observed();
    void pageAdded(int number);
    void pausedChanged();
    void finishingChanged();
    void finishedPagesChanged();
    void finished(const QString &documentId);
    void failed(const QString &reason);

  private:
    void start(const documents::Document &document);
    void observe(const QVideoFrame &frame);
    void show(const scanning::ScanObservation &observation);
    void setFinishing(bool finishing);
    void setFinishedPages(int pages);

    documents::DocumentRepository &m_repository;
    const scanning::PageImaging &m_imaging;
    const documents::PdfWriter &m_pdfWriter;
    scanning::TextReader &m_textReader;
    const Settings &m_settings;

    QPointer<QVideoSink> m_videoSink;
    // Only the worker thread touches a session once it has started.
    std::shared_ptr<scanning::ScanSession> m_session;
    QThreadPool m_worker;
    QElapsedTimer m_clock;
    bool m_observing = false;

    Phase m_phase = Searching;
    QList<QPointF> m_outline;
    QImage m_preview;
    int m_pageCount = 0;
    bool m_paused = false;
    bool m_finishing = false;
    int m_finishedPages = 0;
};

} // namespace asuka::ui
