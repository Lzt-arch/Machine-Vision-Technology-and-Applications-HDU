#pragma once
#include "ExerciseIO.hpp"
#include <opencv2/geometry/2d.hpp>
#include <array>

namespace mv {
using Quad = std::array<cv::Point2f, 4>;

inline bool validQuad(const Quad& quad) {
    const std::vector<cv::Point2f> polygon(quad.begin(), quad.end());
    return cv::isContourConvex(polygon) && std::abs(cv::contourArea(polygon)) > 1.0;
}

inline Quad orderedQuad(const std::vector<cv::Point>& corners) {
    const auto sum = [](const auto& p) { return p.x + p.y; };
    const auto diff = [](const auto& p) { return p.y - p.x; };
    const auto bySum = [&](const auto& a, const auto& b) { return sum(a) < sum(b); };
    const auto byDiff = [&](const auto& a, const auto& b) { return diff(a) < diff(b); };
    return { *std::min_element(corners.begin(), corners.end(), bySum),
             *std::min_element(corners.begin(), corners.end(), byDiff),
             *std::max_element(corners.begin(), corners.end(), bySum),
             *std::max_element(corners.begin(), corners.end(), byDiff) };
}

inline cv::Mat rectify(const cv::Mat& image, const Quad& corners, cv::Size size) {
    if (!validQuad(corners) || size.width < 2 || size.height < 2)
        throw std::runtime_error("Invalid quadrilateral for perspective correction.");
    const Quad dest{{{0, 0}, {float(size.width - 1), 0},
                     {float(size.width - 1), float(size.height - 1)}, {0, float(size.height - 1)}}};
    const cv::Mat matrix = cv::getPerspectiveTransform(corners.data(), dest.data());
    std::cout << "Perspective matrix:\n" << matrix << '\n';
    cv::Mat corrected;
    cv::warpPerspective(image, corrected, matrix, size);
    return corrected;
}

inline cv::Mat drawQuad(const cv::Mat& image, const Quad& quad) {
    cv::Mat visual = image.clone();
    for (size_t i = 0; i < quad.size(); ++i) {
        const cv::Point point(quad[i]);
        cv::line(visual, point, cv::Point(quad[(i + 1) % quad.size()]), {0, 220, 0}, 2, cv::LINE_AA);
        cv::circle(visual, point, 5, {0, 0, 255}, cv::FILLED, cv::LINE_AA);
        label(visual, std::to_string(i + 1), point + cv::Point(8, 20));
    }
    return visual;
}
}
