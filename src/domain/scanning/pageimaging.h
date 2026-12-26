#pragma once

#include "domain/scanning/pageoutline.h"

#include <QImage>
#include <QRectF>
#include <optional>

namespace asuka::scanning
{

struct FoundPage {
    PageOutline outline;
    /// Only comparable between frames of the same page.
    double sharpness = 0;
};

class PageImaging
{
  public:
    virtual ~PageImaging() = default;

    /// Looks only inside the area, but the outline is still relative to the whole frame.
    virtual std::optional<FoundPage> findPage(const QImage &frame, const QRectF &area) const = 0;

    virtual QImage flatten(const QImage &frame, const PageOutline &outline) const = 0;
    virtual QImage flattenSmall(const QImage &frame, const PageOutline &outline,
                                int longestSide) const = 0;
};

} // namespace asuka::scanning
