#include "domain/scanning/pagetext.h"
#include "support/books.h"

#include <QTest>

using namespace asuka;
using namespace asuka::scanning;

class PageTextTest : public QObject
{
    Q_OBJECT

  private slots:
    void tellsPagesApart()
    {
        const PageText first = PageText::of(books::domCasmurro[0]);
        QVERIFY(first.isReadable());
        QVERIFY(first.isSurelySamePageAs(first));
        QVERIFY(first.isSurelyAnotherPageThan(PageText::of(books::domCasmurro[1])));
    }

    void toleratesMistakesInReading()
    {
        QString misread = books::domCasmurro[0].toUpper();
        misread.replace("CIDADE", "C1DADE").replace("CHAPÉU", "CHAP£U").replace("VERSOS", "VER5OS");
        QVERIFY(PageText::of(misread).isSurelySamePageAs(PageText::of(books::domCasmurro[0])));
    }

    void isNotReadableWithoutEnoughText()
    {
        QVERIFY(!PageText::of("").isReadable());
        QVERIFY(!PageText::of("CAPÍTULO II\nDo livro").isReadable());
        QCOMPARE(PageText::of("").similarityTo(PageText::of("")), 0.0);
    }
};

QTEST_GUILESS_MAIN(PageTextTest)
#include "tst_pagetext.moc"
