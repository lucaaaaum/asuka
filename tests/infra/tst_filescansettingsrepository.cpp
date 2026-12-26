#include "infra/scanning/filescansettingsrepository.h"

#include <QSettings>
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

    void keepsTheArea()
    {
        const QTemporaryDir directory;
        const QString path = directory.filePath("asuka.ini");
        QCOMPARE(FileScanSettingsRepository(path).load().area, wholeFrame);
        const QRectF area(0.25, 0.125, 0.5, 0.75);
        FileScanSettingsRepository(path).save({.area = area});
        QCOMPARE(FileScanSettingsRepository(path).load().area, area);
    }

    void ignoresAnUnusableArea_data()
    {
        QTest::addColumn<QStringList>("sides");
        QTest::newRow("not numbers") << QStringList{"a", "b", "c", "d"};
        QTest::newRow("too few") << QStringList{"0.1", "0.1"};
        QTest::newRow("too small") << QStringList{"0.1", "0.1", "0.01", "0.5"};
        QTest::newRow("outside") << QStringList{"2", "2", "0.5", "0.5"};
        QTest::newRow("nan") << QStringList{"nan", "0", "nan", "1"};
    }
    void ignoresAnUnusableArea()
    {
        QFETCH(const QStringList, sides);
        const QTemporaryDir directory;
        const QString path = directory.filePath("asuka.ini");
        QSettings(path, QSettings::IniFormat).setValue("scanning/area", sides);
        QCOMPARE(FileScanSettingsRepository(path).load().area, wholeFrame);
    }
};

QTEST_GUILESS_MAIN(FileScanSettingsRepositoryTest)
#include "tst_filescansettingsrepository.moc"
