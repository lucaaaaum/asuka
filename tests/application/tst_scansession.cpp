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
    fakes::ScriptedTextReader reader;
    TextReader *textReader = nullptr;

    ScanSession sessionOf(const documents::Document &document)
    {
        return ScanSession(
            repository, imaging, textReader, [] { return QDateTime::currentDateTimeUtc(); },
            document);
    }
    static documents::Document newDocument()
    {
        return documents::Document::create("Dom Casmurro", QDateTime::currentDateTimeUtc());
    }

  private slots:
    void init()
    {
        repository.failing = false;
        reader = {};
        textReader = nullptr;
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

    void looksForPagesInTheAreaAskedFor()
    {
        ScanSession session = sessionOf(newDocument());
        session.observe(books::page(1), 0ms);
        QCOMPARE(imaging.searchedArea, wholeFrame);
        session.observe(books::page(1), 100ms, {0.2, 0.2, 0.5, 0.5});
        QCOMPARE(imaging.searchedArea, QRectF(0.2, 0.2, 0.5, 0.5));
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

    void aHandPassingByRepeatsNoPage()
    {
        ScanSession session = sessionOf(newDocument());
        session.observe(books::page(1), 0ms);
        session.observe(books::page(1), 800ms);
        QCOMPARE(session.observe(books::withHand(books::page(1)), 1000ms).phase,
                 ScanPhase::Steadying);
        session.observe(books::page(1), 1200ms);
        const auto observation = session.observe(books::page(1), 2000ms);
        QCOMPARE(observation.phase, ScanPhase::Scanned);
        QCOMPARE(observation.pageCount, 1);
    }

    void inDoubtATurnedPageIsScanned()
    {
        QImage alike = books::page(1);
        QPainter painter(&alike);
        painter.setOpacity(0.65);
        painter.drawImage(0, 0, books::page(2));
        painter.end();
        const auto first = PageFingerprint::of(books::page(1));
        const auto second = PageFingerprint::of(alike);
        QVERIFY2(!first.isSurelySamePageAs(second) && !first.isSurelyAnotherPageThan(second),
                 qPrintable(QString::number(first.similarityTo(second).value_or(-1))));

        ScanSession session = sessionOf(newDocument());
        session.observe(books::page(1), 0ms);
        session.observe(books::page(1), 800ms);
        session.observe(books::withHand(books::page(1)), 1000ms);
        session.observe(alike, 1200ms);
        QCOMPARE(session.observe(alike, 2000ms).pageCount, 2);
    }

    void aClearTextHasTheLastWord()
    {
        textReader = &reader;
        const QImage first = books::page(1);
        ScanSession session = sessionOf(newDocument());
        auto turnTo = [&, at = 0ms](const QImage &page, const QString &text) mutable {
            reader.script = [text](const QImage &) { return text; };
            session.observe(books::withHand(page), at += 1000ms);
            session.observe(page, at += 100ms);
            return session.observe(page, at += 800ms).pageCount;
        };
        QCOMPARE(turnTo(first, books::domCasmurro[0]), 1);
        QCOMPARE(reader.readings, 0);
        reader.script = [](const QImage &) { return books::domCasmurro[0]; };
        QCOMPARE(turnTo(first, books::domCasmurro[0]), 1);
        QCOMPARE(reader.readings, 2);
        QCOMPARE(turnTo(first, books::domCasmurro[1]), 2);
        QCOMPARE(turnTo(books::page(2), books::domCasmurro[1]), 2);
        QCOMPARE(reader.readings, 4);
        QCOMPARE(turnTo(books::page(3), QString()), 3);
        QCOMPARE(turnTo(books::page(3), QString()), 3);
    }

    void aPoorReadingLeavesItToTheLooks()
    {
        textReader = &reader;
        ScanSession session = sessionOf(newDocument());
        session.observe(books::page(1), 0ms);
        session.observe(books::page(1), 800ms);
        const QStringList words = books::domCasmurro[0].split(' ');
        const QString half = words.mid(0, words.size() / 2).join(' ');
        const QString poor = words.mid(0, words.size() / 4).join(' ') + books::domCasmurro[1];
        const auto first = PageText::of(half);
        const auto second = PageText::of(poor);
        QVERIFY2(!first.isSurelySamePageAs(second) && !first.isSurelyAnotherPageThan(second),
                 qPrintable(QString::number(first.similarityTo(second))));
        reader.script = [&](const QImage &) { return reader.readings == 1 ? half : poor; };
        session.observe(books::withHand(books::page(1)), 1000ms);
        session.observe(books::page(1), 1200ms);
        QCOMPARE(session.observe(books::page(1), 2000ms).pageCount, 1);
        QCOMPARE(reader.readings, 2);
    }

    void resumesWithoutRepeatingTheLastPage()
    {
        ScanSession first = sessionOf(newDocument());
        first.observe(books::page(1), 0ms);
        first.observe(books::page(1), 800ms);

        ScanSession second = sessionOf(*repository.find(first.document().id()));
        second.observe(books::page(1), 0ms);
        const auto observation = second.observe(books::page(1), 800ms);
        QCOMPARE(observation.phase, ScanPhase::Scanned);
        QCOMPARE(observation.pageCount, 1);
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
