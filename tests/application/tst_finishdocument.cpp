#include "application/documents/finishdocument.h"
#include "application/documents/renamedocument.h"
#include "support/books.h"
#include "support/fakes.h"

#include <QTest>

using namespace asuka;
using namespace asuka::documents;

class FinishDocumentTest : public QObject
{
    Q_OBJECT

  private:
    const QDateTime now = QDateTime::currentDateTimeUtc();

    Document storedBook(fakes::MemoryRepository &repository, int pages) const
    {
        Document document = Document::create("Dom Casmurro", now);
        for (int number = 1; number <= pages; ++number)
            repository.savePageImage(document.id(), document.addPage(now), books::page(number));
        repository.save(document);
        return document;
    }

  private slots:
    void writesEveryPageInOrder()
    {
        fakes::MemoryRepository repository;
        const Document document = storedBook(repository, 3);
        const fakes::MemoryPdfWriter writer;
        QList<qsizetype> progress;

        finishDocument(repository, writer, document.id(), now,
                       [&](qsizetype page, qsizetype count) {
                           QCOMPARE(count, 3);
                           progress.append(page);
                       });

        QCOMPARE(writer.title, "Dom Casmurro");
        QCOMPARE(writer.pages, QList({books::page(1), books::page(2), books::page(3)}));
        QCOMPARE(progress, QList<qsizetype>({1, 2, 3}));
        QCOMPARE(repository.find(document.id())->status(), DocumentStatus::Finished);
    }

    void staysScanningWhenThePdfFails()
    {
        fakes::MemoryRepository repository;
        const Document document = storedBook(repository, 1);
        fakes::MemoryPdfWriter writer;
        writer.failing = true;
        QVERIFY_THROWS_EXCEPTION(StorageError, finishDocument(repository, writer, document.id(),
                                                              now, [](qsizetype, qsizetype) {}));
        QCOMPARE(repository.find(document.id())->status(), DocumentStatus::Scanning);
    }

    void renamesOnlyWhatExists()
    {
        fakes::MemoryRepository repository;
        const Document document = storedBook(repository, 1);
        renameDocument(repository, document.id(), "Quincas Borba", now);
        QCOMPARE(repository.find(document.id())->title(), "Quincas Borba");
        QVERIFY_THROWS_EXCEPTION(
            StorageError, renameDocument(repository, QUuid::createUuid(), "Quincas Borba", now));
    }
};

QTEST_GUILESS_MAIN(FinishDocumentTest)
#include "tst_finishdocument.moc"
