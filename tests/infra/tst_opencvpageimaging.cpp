#include "domain/scanning/pagefingerprint.h"
#include "infra/scanning/opencvpageimaging.h"
#include "support/books.h"

#include <QLineF>
#include <QTest>

using namespace asuka;
using namespace asuka::scanning;

class OpenCvPageImagingTest : public QObject
{
    Q_OBJECT

  private:
    const OpenCvPageImaging imaging;

  private slots:
    void findsTheCornersOfATiltedPage()
    {
        const auto found = imaging.findPage(books::onTable(books::page(1)));
        QVERIFY(found);
        for (int corner = 0; corner < 4; ++corner) {
            const QPointF seen(found->outline.corners[corner].x() * 1280,
                               found->outline.corners[corner].y() * 720);
            QVERIFY2(
                QLineF(seen, books::tilted[corner]).length() < 12,
                qPrintable(QString("corner %1 at %2, %3").arg(corner).arg(seen.x()).arg(seen.y())));
        }
    }

    void findsNoPageOnAnEmptyTable()
    {
        QVERIFY(!imaging.findPage({}));
        QImage table(1280, 720, QImage::Format_RGB888);
        table.fill(QColor(70, 50, 40));
        QVERIFY(!imaging.findPage(table));
        const QPolygonF tiny(QList<QPointF>{{500, 300}, {600, 300}, {600, 430}, {500, 430}});
        QVERIFY(!imaging.findPage(books::onTable(books::page(1), tiny)));
    }

    void flattensThePage()
    {
        const QImage frame = books::onTable(books::page(1));
        const auto found = imaging.findPage(frame);
        QVERIFY(found);
        const QImage flat = imaging.flatten(frame, found->outline);
        QVERIFY(flat.width() > 550);
        QVERIFY(flat.height() > 480);
        QVERIFY(PageFingerprint::of(flat).isSurelySamePageAs(PageFingerprint::of(books::page(1))));
        QVERIFY(
            PageFingerprint::of(flat).isSurelyAnotherPageThan(PageFingerprint::of(books::page(2))));

        const QImage small = imaging.flattenSmall(frame, found->outline, 320);
        QVERIFY(qAbs(std::max(small.width(), small.height()) - 320) <= 1);
        QVERIFY(PageFingerprint::of(small).isSurelySamePageAs(PageFingerprint::of(flat)));
    }

    void tellsASharpFrameFromABlurredOne()
    {
        const QImage sharp = books::onTable(books::page(1));
        const QImage blurred =
            sharp.scaled(sharp.size() / 6, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                .scaled(sharp.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        const auto first = imaging.findPage(sharp);
        const auto second = imaging.findPage(blurred);
        QVERIFY(first && second);
        QVERIFY(first->sharpness > second->sharpness * 2);
    }
};

QTEST_GUILESS_MAIN(OpenCvPageImagingTest)
#include "tst_opencvpageimaging.moc"
