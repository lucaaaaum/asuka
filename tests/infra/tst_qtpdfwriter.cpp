#include "domain/documents/storageerror.h"
#include "infra/documents/qtpdfwriter.h"
#include "support/books.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace asuka;
using namespace asuka::documents;

class QtPdfWriterTest : public QObject
{
    Q_OBJECT

  private slots:
    void writesOneImagePerPage()
    {
        const QTemporaryDir directory;
        const QString path = directory.filePath("book.pdf");
        QtPdfWriter().write(path, "Dom Casmurro", 3, [](qsizetype index) {
            return books::page(int(index) + 1, index == 1 ? QSize(800, 600) : QSize(600, 800));
        });

        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray pdf = file.readAll();
        QVERIFY(pdf.startsWith("%PDF-"));
        QCOMPARE(pdf.count("/Subtype /Image"), 3);
        QVERIFY(pdf.contains("/Count 3"));
    }

    void leavesNothingBehindWhenAPageFails()
    {
        const QTemporaryDir directory;
        const QString path = directory.filePath("book.pdf");
        const auto unreadable = [](qsizetype index) -> QImage {
            if (index == 1)
                throw StorageError("cannot read the page");
            return books::page(1);
        };
        QVERIFY_THROWS_EXCEPTION(StorageError,
                                 QtPdfWriter().write(path, "Dom Casmurro", 2, unreadable));
        QVERIFY(!QFile::exists(path));
    }
};

QTEST_MAIN(QtPdfWriterTest)
#include "tst_qtpdfwriter.moc"
