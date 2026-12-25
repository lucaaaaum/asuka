#include "domain/documents/storageerror.h"
#include "infra/documents/filedocumentrepository.h"
#include "support/books.h"

#include <QDir>
#include <QTemporaryDir>
#include <QTest>

using namespace asuka;
using namespace asuka::documents;

class FileDocumentRepositoryTest : public QObject
{
    Q_OBJECT

  private:
    const QDateTime now = QDateTime::currentDateTimeUtc();

  private slots:
    void keepsDocumentsBetweenRuns()
    {
        const QTemporaryDir directory;
        Document document = Document::create("Memórias Póstumas de Brás Cubas", now);
        document.addPage(now);
        document.finish(now);
        FileDocumentRepository(directory.path()).save(document);

        const FileDocumentRepository repository(directory.path());
        QCOMPARE(repository.list().size(), 1);
        const auto found = repository.find(document.id());
        QVERIFY(found);
        QCOMPARE(found->title(), document.title());
        QCOMPARE(found->status(), DocumentStatus::Finished);
        QCOMPARE(found->pages(), document.pages());
        QCOMPARE(found->createdAt(), document.createdAt());
        QVERIFY(!repository.find(QUuid::createUuid()));
    }

    void keepsPageImages()
    {
        const QTemporaryDir directory;
        FileDocumentRepository repository(directory.path());
        Document document = Document::create("Dom Casmurro", now);
        const PageId page = document.addPage(now);
        repository.savePageImage(document.id(), page, books::page(1));
        QCOMPARE(repository.pageImage(document.id(), page).size(), books::page(1).size());
        repository.removePageImage(document.id(), page);
        QVERIFY_THROWS_EXCEPTION(StorageError, repository.pageImage(document.id(), page));
    }

    void leavesOutWhatItCannotRead()
    {
        const QTemporaryDir directory;
        FileDocumentRepository repository(directory.path());
        repository.save(Document::create("Dom Casmurro", now));
        const QString broken = QUuid::createUuid().toString(QUuid::WithoutBraces);
        QVERIFY(QDir(directory.path()).mkdir(broken));
        QFile record(directory.filePath(broken + "/document.json"));
        QVERIFY(record.open(QIODevice::WriteOnly));
        record.write("{\"title\":");
        record.close();

        QTest::ignoreMessage(QtWarningMsg, QRegularExpression("cannot read .*document.json"));
        QCOMPARE(repository.list().size(), 1);
        QVERIFY(record.exists());
    }

    void removesEverythingOfADocument()
    {
        const QTemporaryDir directory;
        FileDocumentRepository repository(directory.path());
        Document document = Document::create("Dom Casmurro", now);
        repository.savePageImage(document.id(), document.addPage(now), books::page(1));
        repository.save(document);
        repository.remove(document.id());
        QVERIFY(QDir(directory.path()).isEmpty());
    }

    void tellsWhenItCannotWrite()
    {
        const QTemporaryDir directory;
        QFile file(directory.filePath("file"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        FileDocumentRepository repository(file.fileName());
        QVERIFY_THROWS_EXCEPTION(StorageError,
                                 repository.save(Document::create("Dom Casmurro", now)));
    }
};

QTEST_GUILESS_MAIN(FileDocumentRepositoryTest)
#include "tst_filedocumentrepository.moc"
