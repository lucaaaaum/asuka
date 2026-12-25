#pragma once

#include "domain/scanning/pagefingerprint.h"
#include "domain/scanning/pageoutline.h"

#include <chrono>
#include <optional>

namespace asuka::scanning
{

enum class ScanPhase { Searching, Steadying, Ready, Scanned };

struct PageSighting {
    PageOutline outline;
    PageFingerprint fingerprint;
    std::chrono::milliseconds at;
};

class PageTracker
{
  public:
    static constexpr std::chrono::milliseconds steadyTime{800};
    static constexpr std::chrono::milliseconds toleratedGap{250};

    ScanPhase see(const PageSighting &sighting);
    ScanPhase seeNothing(std::chrono::milliseconds at);

    /// Whether the last sighting is still the one the steady time counts from.
    bool hasJustMoved() const;

    void setLastScanned(const std::optional<PageFingerprint> &fingerprint);

  private:
    bool hasMovedTo(const PageSighting &sighting) const;

    std::optional<PageSighting> m_steadySince;
    std::optional<PageFingerprint> m_lastScanned;
    std::chrono::milliseconds m_lastSeen{0};
    ScanPhase m_phase = ScanPhase::Searching;
};

} // namespace asuka::scanning
