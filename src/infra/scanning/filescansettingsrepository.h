#pragma once

#include "domain/scanning/scansettings.h"

#include <QString>

namespace asuka::scanning
{

class FileScanSettingsRepository : public ScanSettingsRepository
{
  public:
    explicit FileScanSettingsRepository(const QString &path);

    ScanSettings load() const override;
    void save(const ScanSettings &settings) override;

  private:
    QString m_path;
};

} // namespace asuka::scanning
