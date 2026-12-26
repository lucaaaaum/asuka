#include "domain/scanning/pagetext.h"
#include "infra/scanning/tesseracttextreader.h"
#include "support/books.h"

#include <QTemporaryDir>
#include <QTest>

using namespace asuka;
using namespace asuka::scanning;

class TesseractTextReaderTest : public QObject
{
    Q_OBJECT

  private slots:
    void readsAPageWellEnoughToKnowIt()
    {
        TesseractTextReader reader(TesseractTextReader::defaultDataDirectory(), {"por"});
        QVERIFY(reader.isAvailable());
        const PageText read = PageText::of(reader.read(books::printed(books::domCasmurro[0])));
        QVERIFY(read.isReadable());
        const double similarity = read.similarityTo(PageText::of(books::domCasmurro[0]));
        QVERIFY2(similarity > 0.8, qPrintable(QString::number(similarity)));
        const PageText other = PageText::of(reader.read(books::printed(books::domCasmurro[1])));
        QVERIFY(other.isReadable());
        QVERIFY(read.isSurelyAnotherPageThan(other));
    }

    void readsNothingFromAPageTooBlurred()
    {
        TesseractTextReader reader(TesseractTextReader::defaultDataDirectory(), {"por"});
        const QImage page = books::printed(books::domCasmurro[0]);
        const QImage blurred =
            page.scaled(page.size() / 9, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                .scaled(page.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        QVERIFY(!PageText::of(reader.read(blurred)).isReadable());
    }

    void isNotAvailableWithoutItsData()
    {
        const QTemporaryDir empty;
        TesseractTextReader reader(empty.path(), {"por", "eng"});
        QVERIFY(!reader.isAvailable());
        QCOMPARE(reader.read(books::printed(books::domCasmurro[0])), QString());
    }
};

QTEST_MAIN(TesseractTextReaderTest)
#include "tst_tesseracttextreader.moc"
