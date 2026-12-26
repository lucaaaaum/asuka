#include "infra/scanning/tesseracttextreader.h"

#include <QDir>
#include <QLocale>
#include <algorithm>
#include <tesseract/baseapi.h>
#include <tesseract/resultiterator.h>

namespace asuka::scanning
{

namespace
{
constexpr int longestSide = 1600;
constexpr int usualResolution = 200;
constexpr float confident = 80;

QString confidentWords(tesseract::TessBaseAPI &engine);
} // namespace

TesseractTextReader::TesseractTextReader(const QString &dataDirectory, const QStringList &languages)
    : m_dataDirectory(dataDirectory)
{
    std::copy_if(languages.begin(), languages.end(), std::back_inserter(m_languages),
                 [&](const QString &language) {
                     return QFile::exists(dataDirectory + "/" + language + ".traineddata");
                 });
}

TesseractTextReader::~TesseractTextReader() = default;

QString TesseractTextReader::defaultDataDirectory()
{
    const QStringList places{qEnvironmentVariable("TESSDATA_PREFIX"), "/usr/share/tessdata",
                             "/usr/share/tesseract-ocr/5/tessdata"};
    for (const QString &place : places)
        if (!place.isEmpty() && QDir(place).exists())
            return place;
    return {};
}

QStringList TesseractTextReader::systemLanguages()
{
    QStringList languages{
        QLocale::languageToCode(QLocale::system().language(), QLocale::ISO639Part2T), "eng"};
    languages.removeDuplicates();
    return languages;
}

bool TesseractTextReader::isAvailable() const { return !m_languages.isEmpty(); }

QString TesseractTextReader::read(const QImage &page)
{
    if (page.isNull() || !start())
        return {};
    QImage gray = page.convertToFormat(QImage::Format_Grayscale8);
    if (std::max(gray.width(), gray.height()) > longestSide)
        gray = gray.scaled(longestSide, longestSide, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    m_engine->SetImage(gray.constBits(), gray.width(), gray.height(), 1,
                       static_cast<int>(gray.bytesPerLine()));
    m_engine->SetSourceResolution(usualResolution);
    const QString text = confidentWords(*m_engine);
    m_engine->Clear();
    return text;
}

// Loading the languages takes a while, so it waits for the first page.
bool TesseractTextReader::start()
{
    if (m_engine || m_failed || !isAvailable())
        return m_engine != nullptr;
    auto engine = std::make_unique<tesseract::TessBaseAPI>();
    const QByteArray directory = m_dataDirectory.toUtf8();
    const QByteArray languages = m_languages.join('+').toUtf8();
    m_failed = engine->Init(directory.constData(), languages.constData()) != 0;
    if (m_failed) {
        qWarning("Tesseract cannot read %s from %s", languages.constData(), directory.constData());
        return false;
    }
    m_engine = std::move(engine);
    return true;
}

namespace
{
QString confidentWords(tesseract::TessBaseAPI &engine)
{
    if (engine.Recognize(nullptr) != 0)
        return {};
    const std::unique_ptr<tesseract::ResultIterator> words(engine.GetIterator());
    if (!words)
        return {};
    QStringList confidentOnes;
    do {
        const std::unique_ptr<char[]> word(words->GetUTF8Text(tesseract::RIL_WORD));
        if (word && words->Confidence(tesseract::RIL_WORD) >= confident)
            confidentOnes.append(QString::fromUtf8(word.get()));
    } while (words->Next(tesseract::RIL_WORD));
    return confidentOnes.join(' ');
}
} // namespace

} // namespace asuka::scanning
