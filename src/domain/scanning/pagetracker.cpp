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
    if (isDisturbedBy(sighting)) {
        m_steadySince = sighting;
        m_mayHaveTurned = true;
    }
    if (m_scanned && sighting.fingerprint.isSurelyAnotherPageThan(*m_scanned))
        m_mayHaveTurned = true;

    const auto steadyFor = sighting.at - m_steadySince->at;
    if (!m_mayHaveTurned) {
        m_phase = ScanPhase::Scanned;
        // The light and a hand-held camera drift slowly, unlike a turning page.
        if (steadyFor >= driftTime)
            m_steadySince = sighting;
    } else {
        m_phase = steadyFor >= steadyTime ? ScanPhase::Settled : ScanPhase::Steadying;
    }
    return m_phase;
}

bool PageTracker::isDisturbedBy(const PageSighting &sighting) const
{
    return !m_steadySince || m_steadySince->outline.distanceTo(sighting.outline) > steadyDistance ||
           sighting.look.hasChangedFrom(m_steadySince->look);
}

ScanPhase PageTracker::seeNothing(std::chrono::milliseconds at)
{
    if (at - m_lastSeen > toleratedGap) {
        m_steadySince.reset();
        m_mayHaveTurned = true;
        m_phase = ScanPhase::Searching;
    }
    return m_phase;
}

bool PageTracker::hasJustMoved() const { return m_steadySince && m_steadySince->at == m_lastSeen; }

void PageTracker::markScanned(const PageFingerprint &fingerprint)
{
    m_scanned = fingerprint;
    m_mayHaveTurned = false;
}

void PageTracker::forgetScanned()
{
    m_scanned.reset();
    m_steadySince.reset();
    m_mayHaveTurned = true;
}

} // namespace asuka::scanning
