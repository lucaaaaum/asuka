#pragma once

#include "domain/scanning/pagefingerprint.h"
#include "domain/scanning/pagelook.h"
#include "domain/scanning/pageoutline.h"

#include <chrono>
#include <optional>

namespace asuka::scanning
{

enum class ScanPhase { Searching, Steadying, Settled, Scanned };

struct PageSighting {
    PageOutline outline;
    PageLook look;
    PageFingerprint fingerprint;
    std::chrono::milliseconds at;
};

class PageTracker
{
  public:
    static constexpr std::chrono::milliseconds steadyTime{800};
    static constexpr std::chrono::milliseconds toleratedGap{250};
    static constexpr std::chrono::milliseconds driftTime{3000};

    ScanPhase see(const PageSighting &sighting);
    ScanPhase seeNothing(std::chrono::milliseconds at);

    /// Whether the last sighting is the one the steady time counts from.
    bool hasJustMoved() const;

    /// The settled page is dealt with: from now on, only a turn brings another.
    void markScanned(const PageFingerprint &fingerprint);
    void forgetScanned();

  private:
    bool isDisturbedBy(const PageSighting &sighting) const;

    std::optional<PageSighting> m_steadySince;
    std::optional<PageFingerprint> m_scanned;
    bool m_mayHaveTurned = true;
    std::chrono::milliseconds m_lastSeen{0};
    ScanPhase m_phase = ScanPhase::Searching;
};

} // namespace asuka::scanning
