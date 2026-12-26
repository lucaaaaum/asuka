#pragma once

namespace asuka::scanning
{

struct ScanSettings {
    /// Tell a new page from the last one by their text, not only by their looks.
    bool comparesText = false;
};

class ScanSettingsRepository
{
  public:
    virtual ~ScanSettingsRepository() = default;

    virtual ScanSettings load() const = 0;
    virtual void save(const ScanSettings &settings) = 0;
};

} // namespace asuka::scanning
