#include "domain/scanning/pagefingerprint.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace asuka::scanning
{

namespace
{
constexpr int side = 160;
constexpr int neighborhood = 6;
constexpr int regionsPerSide = 5;
constexpr int regionSide = side / regionsPerSide;
constexpr int maximumShift = 3;
constexpr float usualBrightness = 200;
constexpr double faintestPrint = 4;
constexpr double samePageSimilarity = 0.6;
constexpr double anotherPageSimilarity = 0.45;

enum class Direction { Across, Down };

std::vector<float> evenlyLit(const QImage &small);
std::vector<float> standingOut(const std::vector<float> &points, Direction direction);
std::optional<double> regionSimilarity(const std::vector<float> &first,
                                       const std::vector<float> &second, int left, int top);
} // namespace

// The lines of text, the fold of an open book and the edges of its pages are straight and in every
// page, so only what stands out both across and down tells one from another.
PageFingerprint PageFingerprint::of(const QImage &page)
{
    const QImage small = page.scaled(side, side, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                             .convertToFormat(QImage::Format_Grayscale8);
    PageFingerprint fingerprint;
    if (!small.isNull())
        fingerprint.m_details =
            standingOut(standingOut(evenlyLit(small), Direction::Across), Direction::Down);
    return fingerprint;
}

namespace
{
std::vector<float> evenlyLit(const QImage &small)
{
    std::vector<float> points;
    points.reserve(side * side);
    for (int y = 0; y < side; ++y)
        points.insert(points.end(), small.constScanLine(y), small.constScanLine(y) + side);
    const float average =
        std::accumulate(points.begin(), points.end(), 0.0F) / static_cast<float>(points.size());
    if (average > 0)
        for (float &point : points)
            point *= usualBrightness / average;
    return points;
}

std::vector<float> standingOut(const std::vector<float> &points, Direction direction)
{
    const auto indexOf = [direction](int line, int place) {
        return direction == Direction::Across ? line * side + place : place * side + line;
    };
    std::vector<float> details(points.size());
    for (int line = 0; line < side; ++line)
        for (int place = 0; place < side; ++place) {
            const int first = std::max(0, place - neighborhood);
            const int last = std::min(side - 1, place + neighborhood);
            float sum = 0;
            for (int beside = first; beside <= last; ++beside)
                sum += points[indexOf(line, beside)];
            details[indexOf(line, place)] =
                points[indexOf(line, place)] - sum / static_cast<float>(last - first + 1);
        }
    return details;
}
} // namespace

bool PageFingerprint::isSurelySamePageAs(const PageFingerprint &other) const
{
    const auto similarity = similarityTo(other);
    return similarity && *similarity >= samePageSimilarity;
}

// Every printed region counts the same, so what two pages share in one place, however strong, does
// not hide that the others differ.
std::optional<double> PageFingerprint::similarityTo(const PageFingerprint &other) const
{
    if (m_details.empty() || other.m_details.empty())
        return std::nullopt;
    double sum = 0;
    int printedRegions = 0;
    for (int top = 0; top < side; top += regionSide)
        for (int left = 0; left < side; left += regionSide)
            if (const auto similarity = regionSimilarity(m_details, other.m_details, left, top)) {
                sum += *similarity;
                ++printedRegions;
            }
    return printedRegions > 0 ? std::optional(sum / printedRegions) : std::nullopt;
}

namespace
{
// The corners found shift slightly from frame to frame, and each region with them.
std::optional<double> regionSimilarity(const std::vector<float> &first,
                                       const std::vector<float> &second, int left, int top)
{
    const int firstX = std::max(left, maximumShift);
    const int lastX = std::min(left + regionSide, side - maximumShift);
    const int firstY = std::max(top, maximumShift);
    const int lastY = std::min(top + regionSide, side - maximumShift);
    const double leastEnergy = faintestPrint * faintestPrint * (lastX - firstX) * (lastY - firstY);

    double best = 0;
    bool isPrinted = false;
    for (int shiftY = -maximumShift; shiftY <= maximumShift; ++shiftY)
        for (int shiftX = -maximumShift; shiftX <= maximumShift; ++shiftX) {
            double product = 0;
            double firstEnergy = 0;
            double secondEnergy = 0;
            for (int y = firstY; y < lastY; ++y)
                for (int x = firstX; x < lastX; ++x) {
                    const double a = first[y * side + x];
                    const double b = second[(y + shiftY) * side + x + shiftX];
                    product += a * b;
                    firstEnergy += a * a;
                    secondEnergy += b * b;
                }
            if (shiftX == 0 && shiftY == 0)
                isPrinted = std::max(firstEnergy, secondEnergy) >= leastEnergy;
            const double energy = std::sqrt(firstEnergy * secondEnergy);
            if (energy > 0)
                best = std::max(best, product / energy);
        }
    return isPrinted ? std::optional(best) : std::nullopt;
}
} // namespace

bool PageFingerprint::isSurelyAnotherPageThan(const PageFingerprint &other) const
{
    const auto similarity = similarityTo(other);
    return similarity && *similarity < anotherPageSimilarity;
}

} // namespace asuka::scanning
