#include "infra/scanning/filescansettingsrepository.h"

#include <QSettings>
#include <QStringList>

namespace asuka::scanning
{

namespace
{
constexpr auto comparesTextKey = "scanning/compares_text";
constexpr auto areaKey = "scanning/area";

QRectF areaFrom(const QStringList &sides);
QStringList sidesOf(const QRectF &area);
} // namespace

FileScanSettingsRepository::FileScanSettingsRepository(const QString &path) : m_path(path) {}

ScanSettings FileScanSettingsRepository::load() const
{
    const QSettings file(m_path, QSettings::IniFormat);
    ScanSettings settings;
    settings.comparesText = file.value(comparesTextKey, settings.comparesText).toBool();
    settings.area = areaFrom(file.value(areaKey).toStringList());
    return settings;
}

namespace
{
QRectF areaFrom(const QStringList &sides)
{
    if (sides.size() != 4)
        return wholeFrame;
    return usableArea(
        {sides[0].toDouble(), sides[1].toDouble(), sides[2].toDouble(), sides[3].toDouble()});
}
} // namespace

void FileScanSettingsRepository::save(const ScanSettings &settings)
{
    QSettings file(m_path, QSettings::IniFormat);
    file.setValue(comparesTextKey, settings.comparesText);
    file.setValue(areaKey, sidesOf(settings.area));
}

namespace
{
QStringList sidesOf(const QRectF &area)
{
    return {QString::number(area.x()), QString::number(area.y()), QString::number(area.width()),
            QString::number(area.height())};
}
} // namespace

} // namespace asuka::scanning
