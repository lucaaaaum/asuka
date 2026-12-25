#include "application/scanning/scansession.h"
#include "support/books.h"
#include "support/fakes.h"

#include <QTest>

using namespace asuka;
using namespace asuka::scanning;
using namespace std::chrono_literals;

class ScanSessionTest : public QObject
{
    Q_OBJECT

  private:
    fakes::MemoryRepository repository;
    fakes::WholeFrameImaging imaging;

    ScanSession sessionOf(const documents::Document &document)
    {
        return ScanSession(
            repository, imaging, [] { return QDateTime::currentDateTimeUtc(); }, document);
    }
    static documents::Document newDocument()
    {
        return documents::Document::create("Dom Casmurro", QDateTime::currentDateTimeUtc());
    }

  private slots:
    void init()
    {
        repository.failing = false;
        imaging.sharpness = 1;
    }

    void scansEachPageOnce()
    {
        ScanSession session = sessionOf(newDocument());
        QCOMPARE(session.observe({}, 0ms).phase, ScanPhase::Searching);
        QVERIFY(!repository.find(session.document().id()));

        for (auto at = 0ms; at < 3000ms; at += 100ms)
            session.observe(books::page(1), at);
        for (auto at = 3000ms; at < 6000ms; at += 100ms)
            session.observe(books::page(2), at);
        const auto observation = session.observe(books::page(2), 6000ms);

        QCOMPARE(observation.phase, ScanPhase::Scanned);
        QCOMPARE(observation.pageCount, 2);
        QCOMPARE(observation.preview, books::page(2));
        QCOMPARE(repository.find(session.document().id())->pages().size(), 2);
    }

    void storesTheSharpestFrame()
    {
        ScanSession session = sessionOf(newDocument());
        QImage sharp = books::page(1);
        sharp.setPixelColor(0, 0, Qt::red);
        session.observe(books::page(1), 0ms);
        imaging.sharpness = 5;
        session.observe(sharp, 400ms);
        imaging.sharpness = 1;
        QVERIFY(session.observe(books::page(1), 800ms).pageAdded);
        QCOMPARE(repository.pageImage({}, session.document().pages().first()), sharp);
    }

    void resumesWithoutRepeatingTheLastPage()
    {
        ScanSession first = sessionOf(newDocument());
        first.observe(books::page(1), 0ms);
        first.observe(books::page(1), 800ms);

        ScanSession second = sessionOf(*repository.find(first.document().id()));
        QCOMPARE(second.observe(books::page(1), 0ms).phase, ScanPhase::Scanned);
        QCOMPARE(second.observe(books::page(1), 5000ms).pageCount, 1);
    }

    void scansADiscardedPageAgain()
    {
        ScanSession session = sessionOf(newDocument());
        session.observe(books::page(1), 0ms);
        session.observe(books::page(1), 800ms);
        const qsizetype images = repository.imageCount();
        session.discardLastPage();
        QCOMPARE(repository.imageCount(), images - 1);
        QCOMPARE(session.observe(books::page(1), 900ms).phase, ScanPhase::Steadying);
        QCOMPARE(session.observe(books::page(1), 1700ms).pageCount, 1);
    }

    void keepsNoPageItCouldNotStore()
    {
        ScanSession session = sessionOf(newDocument());
        session.observe(books::page(1), 0ms);
        repository.failing = true;
        QVERIFY_THROWS_EXCEPTION(documents::StorageError, session.observe(books::page(1), 800ms));
        QVERIFY(session.document().pages().isEmpty());
    }
};

QTEST_GUILESS_MAIN(ScanSessionTest)
#include "tst_scansession.moc"
