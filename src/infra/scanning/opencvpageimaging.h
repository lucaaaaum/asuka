#pragma once

#include "domain/scanning/pageimaging.h"

namespace asuka::scanning
{

class OpenCvPageImaging : public PageImaging
{
  public:
    std::optional<FoundPage> findPage(const QImage &frame, const QRectF &area) const override;
    QImage flatten(const QImage &frame, const PageOutline &outline) const override;
    QImage flattenSmall(const QImage &frame, const PageOutline &outline,
                        int longestSide) const override;
};

} // namespace asuka::scanning
