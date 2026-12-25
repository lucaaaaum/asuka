#include "domain/scanning/pageoutline.h"

#include <QLineF>
#include <algorithm>

namespace asuka::scanning
{

double PageOutline::distanceTo(const PageOutline &other) const
{
    double farthest = 0;
    for (std::size_t corner = 0; corner < corners.size(); ++corner)
        farthest = std::max(farthest, QLineF(corners[corner], other.corners[corner]).length());
    return farthest;
}

} // namespace asuka::scanning
