#pragma once

#include <QRectF>

namespace asuka::scanning
{

/// Where pages are looked for, from 0 to 1 across the frame.
inline constexpr QRectF wholeFrame{0, 0, 1, 1};
inline constexpr double smallestAreaSide = 0.1;

/// The part of the area inside the frame, or the whole frame when hardly anything is left of it.
inline QRectF usableArea(const QRectF &area)
{
    const QRectF inside = area.normalized() & wholeFrame;
    const bool isUsable = inside.width() >= smallestAreaSide && inside.height() >= smallestAreaSide;
    return isUsable ? inside : wholeFrame;
}

} // namespace asuka::scanning
