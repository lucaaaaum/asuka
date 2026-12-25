#include "infra/documents/filedocumentrepository.h"
#include "infra/documents/qtpdfwriter.h"
#include "infra/scanning/opencvpageimaging.h"
#include "ui/librarymodel.h"
#include "ui/scanner.h"

#include <QGuiApplication>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStandardPaths>
#include <QTranslator>

int main(int argc, char *argv[])
{
    QGuiApplication application(argc, argv);
    QGuiApplication::setApplicationName("asuka");
    QGuiApplication::setApplicationVersion(ASUKA_VERSION);
    QQuickStyle::setStyle("Material");

    QTranslator translator;
    if (translator.load(QLocale(), "asuka", "_", ":/i18n"))
        QGuiApplication::installTranslator(&translator);

    asuka::documents::FileDocumentRepository repository(
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/documents");
    const asuka::scanning::OpenCvPageImaging imaging;
    const asuka::documents::QtPdfWriter pdfWriter;
    asuka::ui::LibraryModel library(repository);
    asuka::ui::Scanner scanner(repository, imaging, pdfWriter);

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &application,
        [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.setInitialProperties(
        {{"library", QVariant::fromValue(&library)}, {"scanner", QVariant::fromValue(&scanner)}});
    engine.loadFromModule("Asuka", "Main");

    return QGuiApplication::exec();
}
