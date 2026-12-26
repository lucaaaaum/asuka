#include "domain/scanning/pagefingerprint.h"

#include <algorithm>
#include <cmath>

namespace asuka::scanning
{

namespace
{
constexpr int width = 96;
constexpr int height = 128;
constexpr int neighborhood = 6;
constexpr int maximumShift = 3;
constexpr double samePageSimilarity = 0.65;
constexpr double anotherPageSimilarity = 0.45;

float averageBeside(const QImage &image, int x, int y);
double shiftedSimilarity(const std::vector<float> &first, const std::vector<float> &second,
                         int shiftX, int shiftY);
} // namespace

// Pages of text are all alike in their margins, lighting and lines, so only what
// stands out within its own line tells one from another.
PageFingerprint PageFingerprint::of(const QImage &page)
{
    const QImage small = page.scaled(width, height, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                             .convertToFormat(QImage::Format_Grayscale8);
    PageFingerprint fingerprint;
    if (small.isNull())
        return fingerprint;
    fingerprint.m_details.reserve(width * height);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            fingerprint.m_details.push_back(small.constScanLine(y)[x] - averageBeside(small, x, y));
    return fingerprint;
}

namespace
{
float averageBeside(const QImage &image, int x, int y)
{
    const int first = std::max(0, x - neighborhood);
    const int last = std::min(width - 1, x + neighborhood);
    int sum = 0;
    for (int column = first; column <= last; ++column)
        sum += image.constScanLine(y)[column];
    return static_cast<float>(sum) / static_cast<float>(last - first + 1);
}
} // namespace

bool PageFingerprint::isSurelySamePageAs(const PageFingerprint &other) const
{
    return similarityTo(other) >= samePageSimilarity;
}

// The corners found shift slightly from frame to frame, and the page with them.
double PageFingerprint::similarityTo(const PageFingerprint &other) const
{
    if (m_details.empty() || other.m_details.empty())
        return 0;
    double best = 0;
    for (int shiftY = -maximumShift; shiftY <= maximumShift; ++shiftY)
        for (int shiftX = -maximumShift; shiftX <= maximumShift; ++shiftX)
            best = std::max(best, shiftedSimilarity(m_details, other.m_details, shiftX, shiftY));
    return best;
}

namespace
{
double shiftedSimilarity(const std::vector<float> &first, const std::vector<float> &second,
                         int shiftX, int shiftY)
{
    double product = 0;
    double firstEnergy = 0;
    double secondEnergy = 0;
    for (int y = maximumShift; y < height - maximumShift; ++y)
        for (int x = maximumShift; x < width - maximumShift; ++x) {
            const double a = first[y * width + x];
            const double b = second[(y + shiftY) * width + x + shiftX];
            product += a * b;
            firstEnergy += a * a;
            secondEnergy += b * b;
        }
    const double energy = std::sqrt(firstEnergy * secondEnergy);
    return energy > 0 ? product / energy : 0;
}
} // namespace

bool PageFingerprint::isSurelyAnotherPageThan(const PageFingerprint &other) const
{
    return similarityTo(other) < anotherPageSimilarity;
}

} // namespace asuka::scanning
