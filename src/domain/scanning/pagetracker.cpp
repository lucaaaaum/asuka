#include "domain/scanning/pagetracker.h"

namespace asuka::scanning
{

namespace
{
constexpr double steadyDistance = 0.02;
}

ScanPhase PageTracker::see(const PageSighting &sighting)
{
    m_lastSeen = sighting.at;
    if (hasMovedTo(sighting))
        m_steadySince = sighting;

    if (m_lastScanned && sighting.fingerprint.isSamePageAs(*m_lastScanned))
        m_phase = ScanPhase::Scanned;
    else if (sighting.at - m_steadySince->at >= steadyTime)
        m_phase = ScanPhase::Ready;
    else
        m_phase = ScanPhase::Steadying;
    return m_phase;
}

bool PageTracker::hasMovedTo(const PageSighting &sighting) const
{
    return !m_steadySince || m_steadySince->outline.distanceTo(sighting.outline) > steadyDistance ||
           !m_steadySince->fingerprint.isSamePageAs(sighting.fingerprint);
}

ScanPhase PageTracker::seeNothing(std::chrono::milliseconds at)
{
    if (at - m_lastSeen > toleratedGap) {
        m_steadySince.reset();
        m_phase = ScanPhase::Searching;
    }
    return m_phase;
}

bool PageTracker::hasJustMoved() const { return m_steadySince && m_steadySince->at == m_lastSeen; }

void PageTracker::setLastScanned(const std::optional<PageFingerprint> &fingerprint)
{
    m_lastScanned = fingerprint;
    m_steadySince.reset();
}

} // namespace asuka::scanning
