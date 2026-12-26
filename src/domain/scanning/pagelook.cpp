#include "domain/scanning/pagelook.h"

#include <cmath>
#include <numeric>

namespace asuka::scanning
{

namespace
{
constexpr int columns = 24;
constexpr int rows = 32;
constexpr double noticeableChange = 0.12;
constexpr double disturbedShare = 0.04;
} // namespace

PageLook PageLook::of(const QImage &page)
{
    const QImage small = page.scaled(columns, rows, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                             .convertToFormat(QImage::Format_Grayscale8);
    PageLook look;
    if (small.isNull())
        return look;
    for (int y = 0; y < rows; ++y)
        look.m_areas.insert(look.m_areas.end(), small.constScanLine(y),
                            small.constScanLine(y) + columns);

    // Cameras adjust their exposure on their own, which is no change of the page.
    const double average = std::accumulate(look.m_areas.begin(), look.m_areas.end(), 0.0) /
                           static_cast<double>(look.m_areas.size());
    if (average > 0)
        for (double &area : look.m_areas)
            area /= average;
    return look;
}

bool PageLook::hasChangedFrom(const PageLook &other) const
{
    if (m_areas.size() != other.m_areas.size())
        return true;
    std::size_t changed = 0;
    for (std::size_t area = 0; area < m_areas.size(); ++area)
        if (std::abs(m_areas[area] - other.m_areas[area]) > noticeableChange)
            ++changed;
    return static_cast<double>(changed) > disturbedShare * static_cast<double>(m_areas.size());
}

} // namespace asuka::scanning
