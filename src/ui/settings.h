#pragma once

#include "domain/scanning/scansettings.h"
#include "domain/scanning/textreader.h"

#include <QObject>
#include <QtQml/qqmlregistration.h>

namespace asuka::ui
{

class Settings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("main creates it, with the repository")
    Q_PROPERTY(bool canReadText READ canReadText CONSTANT)
    Q_PROPERTY(bool comparesText READ comparesText WRITE setComparesText NOTIFY comparesTextChanged)

  public:
    Settings(scanning::ScanSettingsRepository &repository, const scanning::TextReader &textReader,
             QObject *parent = nullptr);

    bool canReadText() const { return m_textReader.isAvailable(); }
    bool comparesText() const { return canReadText() && m_settings.comparesText; }
    void setComparesText(bool compares);

  signals:
    void comparesTextChanged();

  private:
    scanning::ScanSettingsRepository &m_repository;
    const scanning::TextReader &m_textReader;
    scanning::ScanSettings m_settings;
};

} // namespace asuka::ui
