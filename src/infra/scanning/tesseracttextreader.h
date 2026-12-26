#pragma once

#include "domain/scanning/textreader.h"

#include <QStringList>
#include <memory>

namespace tesseract
{
class TessBaseAPI;
}

namespace asuka::scanning
{

class TesseractTextReader : public TextReader
{
  public:
    /// Reads the languages, as ISO 639-2 codes, whose data is in the directory.
    TesseractTextReader(const QString &dataDirectory, const QStringList &languages);
    ~TesseractTextReader() override;

    static QString defaultDataDirectory();
    static QStringList systemLanguages();

    bool isAvailable() const override;
    QString read(const QImage &page) override;

  private:
    bool start();

    QString m_dataDirectory;
    QStringList m_languages;
    std::unique_ptr<tesseract::TessBaseAPI> m_engine;
    bool m_failed = false;
};

} // namespace asuka::scanning
