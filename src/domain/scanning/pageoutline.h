#pragma once

#include <QPointF>
#include <array>

namespace asuka::scanning
{

/// Clockwise from the top left, from 0 to 1 across the frame.
struct PageOutline {
    std::array<QPointF, 4> corners;

    double distanceTo(const PageOutline &other) const;
};

} // namespace asuka::scanning
