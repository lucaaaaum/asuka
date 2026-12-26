#include "infra/scanning/filescansettingsrepository.h"

#include <QTemporaryDir>
#include <QTest>

using namespace asuka::scanning;

class FileScanSettingsRepositoryTest : public QObject
{
    Q_OBJECT

  private slots:
    void comparesNoTextUnlessChosen()
    {
        const QTemporaryDir directory;
        const QString path = directory.filePath("asuka.ini");
        QVERIFY(!FileScanSettingsRepository(path).load().comparesText);
        FileScanSettingsRepository(path).save({.comparesText = true});
        QVERIFY(FileScanSettingsRepository(path).load().comparesText);
    }
};

QTEST_GUILESS_MAIN(FileScanSettingsRepositoryTest)
#include "tst_filescansettingsrepository.moc"
