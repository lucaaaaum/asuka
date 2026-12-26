#include "infra/scanning/filescansettingsrepository.h"

#include <QSettings>

namespace asuka::scanning
{

namespace
{
constexpr auto comparesTextKey = "scanning/compares_text";
}

FileScanSettingsRepository::FileScanSettingsRepository(const QString &path) : m_path(path) {}

ScanSettings FileScanSettingsRepository::load() const
{
    const QSettings file(m_path, QSettings::IniFormat);
    ScanSettings settings;
    settings.comparesText = file.value(comparesTextKey, settings.comparesText).toBool();
    return settings;
}

void FileScanSettingsRepository::save(const ScanSettings &settings)
{
    QSettings file(m_path, QSettings::IniFormat);
    file.setValue(comparesTextKey, settings.comparesText);
}

} // namespace asuka::scanning
