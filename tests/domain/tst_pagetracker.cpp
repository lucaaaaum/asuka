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
    static PageSighting sighting(int page, std::chrono::milliseconds at, double shift = 0)
    {
        PageOutline outline{{QPointF(0.2, 0.2), {0.8, 0.2}, {0.8, 0.8}, {0.2, 0.8}}};
        for (QPointF &corner : outline.corners)
            corner.rx() += shift;
        return {outline, PageFingerprint::of(books::page(page)), at};
    }

  private slots:
    void tellsPagesApart()
    {
        for (int number = 1; number <= 30; ++number) {
            const auto page = PageFingerprint::of(books::page(number));
            const auto next = PageFingerprint::of(books::page(number + 1));
            QVERIFY2(page.isSamePageAs(page), qPrintable(QString::number(number)));
            QVERIFY2(!page.isSamePageAs(next),
                     qPrintable(QString::number(page.similarityTo(next))));
        }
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
        const double similarity =
            PageFingerprint::of(page).similarityTo(PageFingerprint::of(darker));
        QVERIFY2(PageFingerprint::of(page).isSamePageAs(PageFingerprint::of(darker)),
                 qPrintable(QString::number(similarity)));
    }

    void isReadyOnceSteady()
    {
        PageTracker tracker;
        QCOMPARE(tracker.seeNothing(0ms), ScanPhase::Searching);
        QCOMPARE(tracker.see(sighting(1, 100ms)), ScanPhase::Steadying);
        QCOMPARE(tracker.see(sighting(1, 899ms, 0.01)), ScanPhase::Steadying);
        QCOMPARE(tracker.see(sighting(1, 900ms)), ScanPhase::Ready);
    }

    void startsOverWhenThePageMovesOrChanges()
    {
        PageTracker tracker;
        tracker.see(sighting(1, 0ms));
        QVERIFY(tracker.hasJustMoved());
        QCOMPARE(tracker.see(sighting(1, 700ms, 0.1)), ScanPhase::Steadying);
        QCOMPARE(tracker.see(sighting(1, 1400ms, 0.1)), ScanPhase::Steadying);
        QCOMPARE(tracker.see(sighting(2, 1450ms, 0.1)), ScanPhase::Steadying);
        QCOMPARE(tracker.see(sighting(2, 2200ms, 0.1)), ScanPhase::Steadying);
        QCOMPARE(tracker.see(sighting(2, 2250ms, 0.1)), ScanPhase::Ready);
    }

    void toleratesShortGapsOnly()
    {
        PageTracker tracker;
        tracker.see(sighting(1, 0ms));
        QCOMPARE(tracker.seeNothing(200ms), ScanPhase::Steadying);
        QCOMPARE(tracker.see(sighting(1, 800ms)), ScanPhase::Ready);
        QCOMPARE(tracker.seeNothing(1100ms), ScanPhase::Searching);
        QCOMPARE(tracker.see(sighting(1, 1200ms)), ScanPhase::Steadying);
    }

    void neverRepeatsTheLastPage()
    {
        PageTracker tracker;
        tracker.setLastScanned(PageFingerprint::of(books::page(1)));
        QCOMPARE(tracker.see(sighting(1, 0ms)), ScanPhase::Scanned);
        QCOMPARE(tracker.see(sighting(1, 5000ms)), ScanPhase::Scanned);
        QCOMPARE(tracker.see(sighting(2, 5100ms)), ScanPhase::Steadying);
        QCOMPARE(tracker.see(sighting(2, 5900ms)), ScanPhase::Ready);
    }
};

QTEST_GUILESS_MAIN(PageTrackerTest)
#include "tst_pagetracker.moc"
