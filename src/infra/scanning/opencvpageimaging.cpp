#include "infra/scanning/opencvpageimaging.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <opencv2/imgproc.hpp>
#include <vector>

namespace asuka::scanning
{

namespace
{
using Corners = std::array<cv::Point2f, 4>;

constexpr int searchSide = 640;
constexpr double smallestArea = 0.12;
constexpr double largestArea = 0.97;
constexpr double widestCosine = 0.5;

QRect pixelsOf(const QRectF &area, const QSize &frame);
cv::Mat smallGray(const QImage &image);
cv::Mat edgesOf(const cv::Mat &gray);
cv::Mat brightPartsOf(const cv::Mat &gray);
std::optional<Corners> largestPage(const cv::Mat &mask);
std::optional<Corners> cornersOf(const std::vector<cv::Point> &contour);
double widestCornerCosine(const Corners &corners);
double sharpnessOf(const cv::Mat &gray, const Corners &corners);
PageOutline relativeToFrame(const Corners &corners, const cv::Size &gray, const QRect &searched,
                            const QSize &frame);
QImage flattenTo(const QImage &frame, const PageOutline &outline, double longestSide);
double distance(const cv::Point2f &a, const cv::Point2f &b);
} // namespace

std::optional<FoundPage> OpenCvPageImaging::findPage(const QImage &frame, const QRectF &area) const
{
    if (frame.isNull())
        return std::nullopt;
    const QRect searched = pixelsOf(area, frame.size());
    const cv::Mat gray = smallGray(frame.copy(searched));
    const auto byEdges = largestPage(edgesOf(gray));
    const auto byBrightness = largestPage(brightPartsOf(gray));
    if (!byEdges && !byBrightness)
        return std::nullopt;

    const auto areaOf = [](const std::optional<Corners> &corners) {
        return corners ? cv::contourArea(*corners) : 0.0;
    };
    const Corners corners = areaOf(byEdges) >= areaOf(byBrightness) ? *byEdges : *byBrightness;
    return FoundPage{relativeToFrame(corners, gray.size(), searched, frame.size()),
                     sharpnessOf(gray, corners)};
}

namespace
{
QRect pixelsOf(const QRectF &area, const QSize &frame)
{
    const QRectF pixels(area.x() * frame.width(), area.y() * frame.height(),
                        area.width() * frame.width(), area.height() * frame.height());
    return pixels.toAlignedRect() & QRect({}, frame);
}

cv::Mat smallGray(const QImage &image)
{
    const QImage full = image.convertToFormat(QImage::Format_Grayscale8);
    const cv::Mat gray(full.height(), full.width(), CV_8UC1, const_cast<uchar *>(full.constBits()),
                       static_cast<std::size_t>(full.bytesPerLine()));
    const double scale = std::min(1.0, double(searchSide) / std::max(gray.cols, gray.rows));
    cv::Mat small;
    cv::resize(gray, small, {}, scale, scale, cv::INTER_AREA);
    return small;
}

cv::Mat edgesOf(const cv::Mat &gray)
{
    cv::Mat blurred;
    cv::GaussianBlur(gray, blurred, {5, 5}, 0);
    cv::Mat edges;
    cv::Canny(blurred, edges, 40, 120);
    cv::dilate(edges, edges, cv::getStructuringElement(cv::MORPH_RECT, {3, 3}));
    return edges;
}

cv::Mat brightPartsOf(const cv::Mat &gray)
{
    cv::Mat blurred;
    cv::GaussianBlur(gray, blurred, {7, 7}, 0);
    cv::Mat bright;
    cv::threshold(blurred, bright, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
    cv::morphologyEx(bright, bright, cv::MORPH_OPEN,
                     cv::getStructuringElement(cv::MORPH_RECT, {9, 9}));
    return bright;
}

std::optional<Corners> largestPage(const cv::Mat &mask)
{
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_LIST, cv::CHAIN_APPROX_SIMPLE);
    const double frameArea = double(mask.cols) * mask.rows;

    std::optional<Corners> largest;
    double area = smallestArea * frameArea;
    for (const auto &contour : contours) {
        if (cv::boundingRect(contour).area() < area)
            continue;
        const auto corners = cornersOf(contour);
        if (!corners || widestCornerCosine(*corners) > widestCosine)
            continue;
        const double contourArea = cv::contourArea(*corners);
        if (contourArea > area && contourArea < largestArea * frameArea) {
            largest = corners;
            area = contourArea;
        }
    }
    return largest;
}

std::optional<Corners> cornersOf(const std::vector<cv::Point> &contour)
{
    std::vector<cv::Point> hull;
    cv::convexHull(contour, hull);
    std::vector<cv::Point> shape;
    cv::approxPolyDP(hull, shape, 0.02 * cv::arcLength(hull, true), true);
    if (shape.size() != 4)
        return std::nullopt;

    const auto [topLeft, bottomRight] = std::minmax_element(
        shape.begin(), shape.end(), [](auto a, auto b) { return a.x + a.y < b.x + b.y; });
    const auto [bottomLeft, topRight] = std::minmax_element(
        shape.begin(), shape.end(), [](auto a, auto b) { return a.x - a.y < b.x - b.y; });
    return Corners{*topLeft, *topRight, *bottomRight, *bottomLeft};
}

double widestCornerCosine(const Corners &corners)
{
    double widest = 0;
    for (std::size_t corner = 0; corner < corners.size(); ++corner) {
        const cv::Point2f toNext = corners[(corner + 1) % 4] - corners[corner];
        const cv::Point2f toPrevious = corners[(corner + 3) % 4] - corners[corner];
        const double lengths = cv::norm(toNext) * cv::norm(toPrevious);
        if (lengths == 0)
            return 1;
        widest = std::max(widest, std::abs(toNext.dot(toPrevious)) / lengths);
    }
    return widest;
}

PageOutline relativeToFrame(const Corners &corners, const cv::Size &gray, const QRect &searched,
                            const QSize &frame)
{
    PageOutline outline;
    std::transform(corners.begin(), corners.end(), outline.corners.begin(),
                   [&](const cv::Point2f &corner) {
                       const double x = searched.x() + corner.x * searched.width() / gray.width;
                       const double y = searched.y() + corner.y * searched.height() / gray.height;
                       return QPointF(x / frame.width(), y / frame.height());
                   });
    return outline;
}

double sharpnessOf(const cv::Mat &gray, const Corners &corners)
{
    const std::vector<cv::Point2f> shape(corners.begin(), corners.end());
    const cv::Rect area = cv::boundingRect(shape) & cv::Rect({}, gray.size());
    cv::Mat changes;
    cv::Laplacian(gray(area), changes, CV_64F);
    cv::Scalar mean;
    cv::Scalar deviation;
    cv::meanStdDev(changes, mean, deviation);
    return deviation[0] * deviation[0];
}
} // namespace

QImage OpenCvPageImaging::flatten(const QImage &frame, const PageOutline &outline) const
{
    return flattenTo(frame, outline, std::numeric_limits<double>::infinity());
}

namespace
{
QImage flattenTo(const QImage &frame, const PageOutline &outline, double longestSide)
{
    const QImage colors = frame.convertToFormat(QImage::Format_RGB888);
    cv::Mat source(colors.height(), colors.width(), CV_8UC3,
                   const_cast<uchar *>(colors.constBits()),
                   static_cast<std::size_t>(colors.bytesPerLine()));

    const auto cornersIn = [&](const cv::Mat &image) {
        Corners corners;
        std::transform(outline.corners.begin(), outline.corners.end(), corners.begin(),
                       [&](const QPointF &corner) {
                           return cv::Point2f(float(corner.x() * image.cols),
                                              float(corner.y() * image.rows));
                       });
        return corners;
    };
    const auto sizeOf = [](const Corners &corners) {
        return cv::Size2d(
            std::max(distance(corners[0], corners[1]), distance(corners[3], corners[2])),
            std::max(distance(corners[0], corners[3]), distance(corners[1], corners[2])));
    };

    Corners corners = cornersIn(source);
    const cv::Size2d found = sizeOf(corners);
    const double scale = longestSide / std::max(found.width, found.height);
    if (scale < 1) {
        cv::Mat smaller;
        cv::resize(source, smaller, {}, scale, scale, cv::INTER_AREA);
        source = smaller;
        corners = cornersIn(source);
    }

    const cv::Size2d size = sizeOf(corners);
    const int width = std::max(1, int(std::lround(size.width)));
    const int height = std::max(1, int(std::lround(size.height)));
    const Corners flat{cv::Point2f(0, 0), cv::Point2f(float(width), 0),
                       cv::Point2f(float(width), float(height)), cv::Point2f(0, float(height))};
    QImage page(width, height, QImage::Format_RGB888);
    cv::Mat target(height, width, CV_8UC3, page.bits(),
                   static_cast<std::size_t>(page.bytesPerLine()));
    cv::warpPerspective(source, target, cv::getPerspectiveTransform(corners.data(), flat.data()),
                        target.size(), cv::INTER_LINEAR, cv::BORDER_REPLICATE);
    return page;
}

double distance(const cv::Point2f &a, const cv::Point2f &b) { return cv::norm(a - b); }
} // namespace

QImage OpenCvPageImaging::flattenSmall(const QImage &frame, const PageOutline &outline,
                                       int longestSide) const
{
    return flattenTo(frame, outline, longestSide);
}

} // namespace asuka::scanning
