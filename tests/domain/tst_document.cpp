#include "domain/documents/document.h"

#include <QTest>
#include <stdexcept>

using namespace asuka::documents;

class DocumentTest : public QObject
{
    Q_OBJECT

  private:
    const QDateTime now = QDateTime::fromString("2026-12-25T15:00:00-03:00", Qt::ISODate);

  private slots:
    void startsScanningWithoutPages()
    {
        const Document document = Document::create("  Dom Casmurro ", now);
        QCOMPARE(document.title(), "Dom Casmurro");
        QCOMPARE(document.status(), DocumentStatus::Scanning);
        QVERIFY(document.pages().isEmpty());
        QCOMPARE(document.createdAt().timeSpec(), Qt::UTC);
    }

    void refusesInvalidTitles()
    {
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, Document::create("  ", now));
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, Document::create(QString(501, 'a'), now));
        Document document = Document::create(QString(500, 'a'), now);
        QVERIFY_THROWS_EXCEPTION(std::invalid_argument, document.rename("", now));
    }

    void onlyFinishesWithPages()
    {
        Document document = Document::create("Dom Casmurro", now);
        QVERIFY_THROWS_EXCEPTION(std::logic_error, document.finish(now));
        QVERIFY_THROWS_EXCEPTION(std::logic_error, document.removeLastPage(now));
        document.addPage(now);
        document.finish(now);
        QCOMPARE(document.status(), DocumentStatus::Finished);
    }

    void changingThePagesTakesItBackToScanning()
    {
        Document document = Document::create("Dom Casmurro", now);
        const PageId first = document.addPage(now);
        document.finish(now);
        const PageId second = document.addPage(now);
        QCOMPARE(document.status(), DocumentStatus::Scanning);
        QCOMPARE(document.pages(), QList<PageId>({first, second}));
        document.finish(now);
        QCOMPARE(document.removeLastPage(now), second);
        QCOMPARE(document.status(), DocumentStatus::Scanning);
    }
};

QTEST_GUILESS_MAIN(DocumentTest)
#include "tst_document.moc"
