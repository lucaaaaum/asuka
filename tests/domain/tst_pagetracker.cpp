#include "domain/scanning/pagetracker.h"
#include "support/books.h"

#include <QTest>

using namespace asuka;
using namespace asuka::scanning;
using namespace std::chrono_literals;

class PageTrackerTest : public QObject
{
    Q_OBJECT

  private:
    static PageSighting sighting(const QImage &page, std::chrono::milliseconds at, double shift = 0)
    {
        PageOutline outline{{QPointF(0.2, 0.2), {0.8, 0.2}, {0.8, 0.8}, {0.2, 0.8}}};
        for (QPointF &corner : outline.corners)
            corner.rx() += shift;
        return {outline, PageLook::of(page), PageFingerprint::of(page), at};
    }

    static PageTracker trackerThatScanned(const QImage &page)
    {
        PageTracker tracker;
        tracker.see(sighting(page, 0ms));
        tracker.see(sighting(page, 800ms));
        tracker.markScanned(PageFingerprint::of(page));
        return tracker;
    }

  private slots:
    void tellsPagesApart()
    {
        for (int number = 1; number <= 30; ++number) {
            const auto page = PageFingerprint::of(books::page(number));
            const auto next = PageFingerprint::of(books::page(number + 1));
            QVERIFY(page.isSurelySamePageAs(page));
            QVERIFY(!page.isSurelyAnotherPageThan(page));
            QVERIFY2(page.isSurelyAnotherPageThan(next),
                     qPrintable(QString::number(page.similarityTo(next).value_or(-1))));
        }
    }

    void theFoldOfAnOpenBookDoesNotMakePagesAlike()
    {
        for (int number = 1; number <= 3; ++number) {
            const auto spread = PageFingerprint::of(books::nearlyBlankSpread(number));
            const auto next = PageFingerprint::of(books::nearlyBlankSpread(number + 1));
            QVERIFY(spread.isSurelySamePageAs(spread));
            QVERIFY2(spread.isSurelyAnotherPageThan(next),
                     qPrintable(QString::number(spread.similarityTo(next).value_or(-1))));
        }
    }

    void isNeverSureOfBlankPages()
    {
        QImage page(600, 800, QImage::Format_RGB888);
        page.fill(QColor(245, 240, 228));
        const auto blank = PageFingerprint::of(page);
        QVERIFY(!blank.isSurelySamePageAs(blank));
        QVERIFY(!blank.isSurelyAnotherPageThan(blank));
        QVERIFY(blank.isSurelyAnotherPageThan(PageFingerprint::of(books::page(1))));
    }

    void knowsAPageUnderAnotherLightAndCrop()
    {
        const QImage page = books::page(1);
        QImage darker = page.copy(6, 8, page.width() - 12, page.height() - 16);
        {
            QPainter painter(&darker);
            QLinearGradient shadow(0, 0, darker.width(), 0);
            shadow.setColorAt(0, QColor(0, 0, 0, 140));
            shadow.setColorAt(1, QColor(0, 0, 0, 0));
            painter.fillRect(darker.rect(), shadow);
        }
        QVERIFY(PageFingerprint::of(page).isSurelySamePageAs(PageFingerprint::of(darker)));
    }

    void noticesAHandButNotTheExposure()
    {
        const PageLook page = PageLook::of(books::page(1));
        QVERIFY(PageLook::of(books::withHand(books::page(1))).hasChangedFrom(page));
        QImage darker = books::page(1);
        QPainter(&darker).fillRect(darker.rect(), QColor(0, 0, 0, 70));
        QVERIFY(!PageLook::of(darker).hasChangedFrom(page));
    }

    void settlesOnceSteady()
    {
        PageTracker tracker;
        const QImage page = books::page(1);
        QCOMPARE(tracker.seeNothing(0ms), ScanPhase::Searching);
        QCOMPARE(tracker.see(sighting(page, 100ms)), ScanPhase::Steadying);
        QCOMPARE(tracker.see(sighting(page, 899ms, 0.01)), ScanPhase::Steadying);
        QCOMPARE(tracker.see(sighting(page, 900ms)), ScanPhase::Settled);
    }

    void startsOverWhenThePageMovesOrIsCovered()
    {
        PageTracker tracker;
        const QImage page = books::page(1);
        tracker.see(sighting(page, 0ms));
        QVERIFY(tracker.hasJustMoved());
        QCOMPARE(tracker.see(sighting(page, 700ms, 0.1)), ScanPhase::Steadying);
        QCOMPARE(tracker.see(sighting(page, 1400ms, 0.1)), ScanPhase::Steadying);
        tracker.see(sighting(books::withHand(page), 1450ms, 0.1));
        tracker.see(sighting(page, 1500ms, 0.1));
        QCOMPARE(tracker.see(sighting(page, 2299ms, 0.1)), ScanPhase::Steadying);
        QCOMPARE(tracker.see(sighting(page, 2300ms, 0.1)), ScanPhase::Settled);
    }

    void toleratesShortGapsOnly()
    {
        PageTracker tracker;
        const QImage page = books::page(1);
        tracker.see(sighting(page, 0ms));
        QCOMPARE(tracker.seeNothing(200ms), ScanPhase::Steadying);
        QCOMPARE(tracker.see(sighting(page, 800ms)), ScanPhase::Settled);
        QCOMPARE(tracker.seeNothing(1100ms), ScanPhase::Searching);
        QCOMPARE(tracker.see(sighting(page, 1200ms)), ScanPhase::Steadying);
    }

    void staysScannedUntilSomethingHappens()
    {
        const QImage page = books::page(1);
        PageTracker tracker = trackerThatScanned(page);
        for (auto at = 900ms; at < 20000ms; at += 500ms)
            QCOMPARE(tracker.see(sighting(page, at, 0.01)), ScanPhase::Scanned);
    }

    void aTurnBringsAPageEvenWhenItLooksTheSame()
    {
        const QImage page = books::page(1);
        PageTracker tracker = trackerThatScanned(page);
        QCOMPARE(tracker.see(sighting(books::withHand(page), 1000ms)), ScanPhase::Steadying);
        QCOMPARE(tracker.see(sighting(page, 1200ms)), ScanPhase::Steadying);
        QCOMPARE(tracker.see(sighting(page, 2000ms)), ScanPhase::Settled);
    }

    void losingThePageCountsAsATurn()
    {
        const QImage page = books::page(1);
        PageTracker tracker = trackerThatScanned(page);
        QCOMPARE(tracker.seeNothing(1200ms), ScanPhase::Searching);
        QCOMPARE(tracker.see(sighting(page, 1300ms)), ScanPhase::Steadying);
    }

    void noticesAnotherPageWithoutSeeingTheTurn()
    {
        PageTracker tracker = trackerThatScanned(books::page(1));
        tracker.see(sighting(books::page(2), 900ms));
        QCOMPARE(tracker.see(sighting(books::page(2), 1700ms)), ScanPhase::Settled);
    }
};

QTEST_GUILESS_MAIN(PageTrackerTest)
#include "tst_pagetracker.moc"
