#include "infra/scanning/opencvpageimaging.h"
#include "support/books.h"
#include "support/fakes.h"
#include "ui/librarymodel.h"
#include "ui/scanner.h"
#include "ui/settings.h"

#include <QCameraDevice>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QTest>
#include <QVideoFrame>
#include <QVideoSink>

using namespace asuka;

class ScreensTest : public QObject
{
    Q_OBJECT

  private:
    struct Application {
        fakes::MemoryRepository repository;
        scanning::OpenCvPageImaging imaging;
        fakes::MemoryPdfWriter pdfWriter;
        fakes::ScriptedTextReader textReader;
        fakes::MemorySettingsRepository settingsRepository;
        std::unique_ptr<ui::Settings> settings;
        std::unique_ptr<ui::LibraryModel> library;
        std::unique_ptr<ui::Scanner> scanner;
        std::unique_ptr<QQmlApplicationEngine> engine;

        void start()
        {
            library = std::make_unique<ui::LibraryModel>(repository);
            settings = std::make_unique<ui::Settings>(settingsRepository, textReader);
            scanner = std::make_unique<ui::Scanner>(repository, imaging, pdfWriter, textReader,
                                                    *settings);
            engine = std::make_unique<QQmlApplicationEngine>();
            engine->setInitialProperties({{"library", QVariant::fromValue(library.get())},
                                          {"scanner", QVariant::fromValue(scanner.get())},
                                          {"settings", QVariant::fromValue(settings.get())},
                                          {"cameraDevice", QVariant::fromValue(QCameraDevice())}});
            engine->loadFromModule("Asuka", "Main");
        }
        QObject *window() const { return engine->rootObjects().value(0); }
        QQuickItem *item(const QString &name) const
        {
            return !window()
                       ? nullptr
                       : itemUnder(static_cast<QQuickWindow *>(window())->contentItem(), name);
        }
        void click(const QString &name) const
        {
            QQuickItem *button = item(name);
            QVERIFY2(button, qPrintable(name));
            QVERIFY(QMetaObject::invokeMethod(button, "clicked"));
        }
        void drag(const QString &name, const QPointF &distance) const
        {
            QQuickItem *handle = item(name);
            QVERIFY2(handle, qPrintable(name));
            const QPointF from = handle->mapToScene({handle->width() / 2, handle->height() / 2});
            auto *view = static_cast<QQuickWindow *>(window());
            QTest::mousePress(view, Qt::LeftButton, {}, from.toPoint());
            QTest::mouseMove(view, (from + distance / 2).toPoint());
            QTest::mouseMove(view, (from + distance).toPoint());
            QTest::mouseRelease(view, Qt::LeftButton, {}, (from + distance).toPoint());
        }
        void showCamera(const QImage &frame) const
        {
            scanner->videoSink()->setVideoFrame(QVideoFrame(frame));
        }

      private:
        static QQuickItem *itemUnder(QQuickItem *parent, const QString &name)
        {
            if (parent->objectName() == name && parent->isVisible())
                return parent;
            for (QQuickItem *child : parent->childItems())
                if (QQuickItem *found = itemUnder(child, name))
                    return found;
            return nullptr;
        }
    };

    static void scan(const Application &application, int page, int expectedCount)
    {
        const QImage frame = books::onTable(books::page(page));
        QTRY_VERIFY_WITH_TIMEOUT((application.showCamera(frame),
                                  application.scanner->pageCount() == expectedCount &&
                                      application.scanner->phase() == ui::Scanner::Scanned),
                                 5000);
    }

  private slots:

    void scansABookFromStartToFinish()
    {
        Application application;
        application.start();
        QVERIFY(application.window());
        QCOMPARE(application.item("documents")->property("count").toInt(), 0);

        application.click("newDocument");
        QTRY_VERIFY(application.item("finish"));
        QVERIFY(!application.item("finish")->isEnabled());
        QCOMPARE(application.item("status")->property("text").toString(), "No camera found.");
        scan(application, 1, 1);
        QVERIFY(!application.scanner->preview().isNull());
        QCOMPARE(application.scanner->outline().size(), 4);
        scan(application, 2, 2);

        application.click("finish");
        QTRY_VERIFY(application.item("openPdf"));
        QCOMPARE(application.pdfWriter.pages.size(), 2);
        QCOMPARE(application.item("pages")->property("count").toInt(), 2);
        QTRY_VERIFY(!application.item("finish"));

        application.click("leave");
        QTRY_VERIFY(application.item("documents"));
        QCOMPARE(application.item("documents")->property("count").toInt(), 1);
    }

    void stopsHalfwayAndGoesOnLater()
    {
        Application application;
        application.start();
        application.click("newDocument");
        QTRY_VERIFY(application.item("finish"));
        scan(application, 1, 1);
        application.click("leave");
        QTRY_VERIFY(application.item("documents"));
        QTRY_VERIFY(!application.item("finish"));
        QCOMPARE(application.library->rowCount(), 1);
        QCOMPARE(application.library->index(0).data(ui::LibraryModel::FinishedRole).toBool(),
                 false);

        QQuickItem *row = nullptr;
        QMetaObject::invokeMethod(application.item("documents"), "itemAtIndex",
                                  Q_RETURN_ARG(QQuickItem *, row), Q_ARG(int, 0));
        QVERIFY(row);
        QVERIFY(QMetaObject::invokeMethod(row, "clicked"));
        QTRY_VERIFY(application.item("finish"));
        QCOMPARE(application.scanner->pageCount(), 1);
        scan(application, 2, 2);
    }

    void givingUpBeforeTheFirstPageLeavesNothing()
    {
        Application application;
        application.start();
        application.click("newDocument");
        QTRY_VERIFY(application.item("leave"));
        application.click("leave");
        QTRY_VERIFY(application.item("documents"));
        QCOMPARE(application.library->rowCount(), 0);
    }

    void scansAPageAgain()
    {
        Application application;
        application.start();
        application.click("newDocument");
        QTRY_VERIFY(application.item("finish"));
        scan(application, 1, 1);
        application.click("discard");
        const QImage frame = books::onTable(books::page(2));
        QTRY_VERIFY((application.showCamera(frame), application.scanner->pageCount() == 0));
        scan(application, 2, 1);
    }

    void tellsWhenStoringFails()
    {
        Application application;
        application.start();
        application.click("newDocument");
        QTRY_VERIFY(application.item("finish"));
        application.repository.failing = true;
        const QSignalSpy failed(application.scanner.get(), &ui::Scanner::failed);
        const QImage frame = books::onTable(books::page(1));
        QTRY_VERIFY((application.showCamera(frame), failed.count() == 1));
        QCOMPARE(failed.at(0).at(0).toString(), "the disk is full");
    }

    void scansOnlyTheChosenArea()
    {
        const QRectF whole(0, 0, 1, 1);
        Application application;
        application.start();
        application.click("newDocument");
        QTRY_VERIFY(application.item("chooseArea"));
        QVERIFY(!application.item("areaBox"));
        const QImage frame = books::onTable(books::page(1));
        QTRY_VERIFY((application.showCamera(frame), application.item("chooseArea")->isEnabled()));

        application.click("chooseArea");
        QTRY_VERIFY(application.item("areaBox"));
        const QQuickItem *video = application.item("scanArea");
        QTRY_COMPARE(qRound(video->width() * 9 / 16), qRound(video->height()));
        QVERIFY(application.scanner->paused());
        QCOMPARE(application.settings->area(), whole);
        application.drag("areaBottomRight", {-60, -30});
        application.drag("areaBox", {-1000, -1000});
        application.click("acceptArea");
        QVERIFY(!application.scanner->paused());
        const QRectF area = application.settings->area();
        QCOMPARE(area.topLeft(), QPointF(0, 0));
        QVERIFY2(area.width() > 0.4 && area.width() < 0.5,
                 qPrintable(QString("%1 x %2").arg(area.width()).arg(area.height())));
        QVERIFY2(area.height() > 0.4 && area.height() < 0.55,
                 qPrintable(QString("%1 x %2").arg(area.width()).arg(area.height())));
        QCOMPARE(application.settingsRepository.settings.area, area);
        QVERIFY(application.item("areaBox"));

        const QSignalSpy observed(application.scanner.get(), &ui::Scanner::observed);
        QTRY_VERIFY(
            (application.showCamera(frame),
             observed.count() > 3 && application.scanner->phase() == ui::Scanner::Searching));
        QCOMPARE(application.scanner->pageCount(), 0);

        application.click("chooseArea");
        application.click("wholeFrame");
        QCOMPARE(application.settings->area(), whole);
        QVERIFY(!application.item("areaBox"));
        scan(application, 1, 1);
    }

    void comparesTextWhenChosen()
    {
        Application application;
        application.start();
        application.click("settings");
        QTRY_VERIFY(application.item("comparesText"));
        QVERIFY(!application.item("comparesText")->property("checked").toBool());
        QVERIFY(QMetaObject::invokeMethod(application.item("comparesText"), "toggle"));
        QVERIFY(QMetaObject::invokeMethod(application.item("comparesText"), "toggled"));
        QVERIFY(application.settingsRepository.settings.comparesText);
        application.click("leave");
        QTRY_VERIFY(application.item("newDocument"));
        QTRY_VERIFY(!application.item("comparesText"));

        application.click("newDocument");
        QTRY_VERIFY(application.item("finish"));
        scan(application, 1, 1);
        scan(application, 2, 2);
        application.scanner->stop();
        QVERIFY(application.textReader.readings > 0);
    }

    void offersNoTextComparisonWithoutAReader()
    {
        Application application;
        application.textReader.available = false;
        application.settingsRepository.settings.comparesText = true;
        application.start();
        QVERIFY(!application.settings->comparesText());
        application.click("settings");
        QTRY_VERIFY(application.item("comparesText"));
        QVERIFY(!application.item("comparesText")->isEnabled());
    }

    void renamesAndDeletes()
    {
        Application application;
        const auto document =
            documents::Document::create("Dom Casmurro", QDateTime::currentDateTimeUtc());
        application.repository.save(document);
        application.start();
        const QString id = document.id().toString(QUuid::WithoutBraces);
        application.library->rename(id, "Quincas Borba");
        QCOMPARE(application.library->titleOf(id), "Quincas Borba");
        const QSignalSpy failed(application.library.get(), &ui::LibraryModel::failed);
        application.library->rename(id, " ");
        QCOMPARE(failed.count(), 1);
        application.library->remove(id);
        QCOMPARE(application.library->rowCount(), 0);
    }
};

QTEST_MAIN(ScreensTest)
#include "tst_screens.moc"
