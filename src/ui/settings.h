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
    Q_PROPERTY(QRectF area READ area WRITE setArea NOTIFY areaChanged)
    Q_PROPERTY(QRectF wholeFrame READ wholeFrame CONSTANT)
    Q_PROPERTY(double smallestAreaSide READ smallestAreaSide CONSTANT)

  public:
    Settings(scanning::ScanSettingsRepository &repository, const scanning::TextReader &textReader,
             QObject *parent = nullptr);

    bool canReadText() const { return m_textReader.isAvailable(); }
    bool comparesText() const { return canReadText() && m_settings.comparesText; }
    void setComparesText(bool compares);
    QRectF area() const { return m_settings.area; }
    void setArea(const QRectF &area);
    QRectF wholeFrame() const { return scanning::wholeFrame; }
    double smallestAreaSide() const { return scanning::smallestAreaSide; }

  signals:
    void comparesTextChanged();
    void areaChanged();

  private:
    scanning::ScanSettingsRepository &m_repository;
    const scanning::TextReader &m_textReader;
    scanning::ScanSettings m_settings;
};

} // namespace asuka::ui
