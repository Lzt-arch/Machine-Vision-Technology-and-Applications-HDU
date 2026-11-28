#pragma once
#include "ExerciseIO.hpp"
#include <opencv2/geometry/2d.hpp>

namespace part_edges {

struct Segment {
    cv::Point2f a, b;
};

inline cv::Point2f direction(const Segment& segment) {
    const auto delta = segment.b - segment.a;
    return delta * (1.0f / static_cast<float>(cv::norm(delta)));
}

inline cv::Point2f centerOf(cv::Rect box) {
    return {box.x + box.width / 2.0f, box.y + box.height / 2.0f};
}

struct Edges {
    cv::Mat canny, labels, stats;
    int outerLabel = 0;

    cv::Rect box(int label) const {
        const int* row = stats.ptr<int>(label);
        return {row[cv::CC_STAT_LEFT], row[cv::CC_STAT_TOP],
                row[cv::CC_STAT_WIDTH], row[cv::CC_STAT_HEIGHT]};
    }

    cv::Mat mask(int label) const {
        return labels == label;
    }

    cv::Mat slotMask() const {
        const cv::Rect outer = box(outerLabel);
        int slot = 0;
        int greatestArea = 0;
        for (int i = 1; i < stats.rows; ++i) {
            if (i == outerLabel) continue;
            const auto bounds = box(i);
            const bool inside = bounds.x > outer.x && bounds.y > outer.y &&
                                bounds.br().x < outer.br().x && bounds.br().y < outer.br().y;
            const int area = stats.at<int>(i, cv::CC_STAT_AREA);
            // The long slot has more Canny pixels than either of the circular holes.
            if (inside && area > greatestArea) {
                slot = i;
                greatestArea = area;
            }
        }
        if (slot == 0) throw std::runtime_error("Could not find the slot inside the workpiece.");
        return mask(slot);
    }
};

inline Edges findEdges(const cv::Mat& original) {
    const int shortSide = std::min(original.rows, original.cols);
    if (shortSide < 48) throw std::runtime_error("Input image is too small.");

    cv::Mat gray, smoothed, centers;
    cv::cvtColor(original, gray, cv::COLOR_BGR2GRAY);
    if (shortSide < 160) cv::GaussianBlur(gray, smoothed, {5, 5}, 1.0);
    else cv::GaussianBlur(gray, smoothed, {7, 7}, 2.0);
    Edges edges;
    cv::Canny(smoothed, edges.canny, 30, 90, 3, true);
    // Ignore straight lines caused by the scan frame, rather than painting over the input.
    const int border = std::max(2, shortSide / 50);
    edges.canny.rowRange(0, border).setTo(0);
    edges.canny.rowRange(gray.rows - border, gray.rows).setTo(0);
    edges.canny.colRange(0, border).setTo(0);
    edges.canny.colRange(gray.cols - border, gray.cols).setTo(0);

    const int count = cv::connectedComponentsWithStats(edges.canny, edges.labels, edges.stats, centers, 8);
    int greatestArea = 0;
    for (int i = 1; i < count; ++i) {
        const int area = edges.stats.at<int>(i, cv::CC_STAT_AREA);
        if (area > greatestArea) {
            edges.outerLabel = i;
            greatestArea = area;
        }
    }
    if (edges.outerLabel == 0) throw std::runtime_error("Could not find the workpiece outline.");
    return edges;
}

struct Candidates {
    std::vector<Segment> lines;
    cv::Rect bounds;
};

inline Candidates hough(const cv::Mat& mask) {
    const cv::Rect bounds = cv::boundingRect(mask);
    const int shortSide = std::min(bounds.width, bounds.height);
    std::vector<cv::Vec4i> raw;
    cv::HoughLinesP(mask, raw, 1, CV_PI / 180,
                    std::max(10, cvRound(shortSide * 0.22)),
                    std::max(12, cvRound(shortSide * 0.30)),
                    std::max(3, cvRound(shortSide * 0.11)));
    Candidates candidates{{}, bounds};
    for (const auto& line : raw) {
        candidates.lines.push_back({{float(line[0]), float(line[1])}, {float(line[2]), float(line[3])}});
    }
    if (candidates.lines.empty()) throw std::runtime_error("Hough did not find any straight edges.");
    return candidates;
}

inline cv::Point2f longAxis(const Candidates& candidates) {
    const auto longest = std::max_element(candidates.lines.begin(), candidates.lines.end(),
        [](const Segment& a, const Segment& b) { return cv::norm(a.b - a.a) < cv::norm(b.b - b.a); });
    const auto axis = direction(*longest);
    return axis.x < 0 ? -axis : axis;
}

inline cv::Point2f midpoint(const Segment& line) {
    return (line.a + line.b) * 0.5f;
}

inline void addEndpoints(std::vector<cv::Point2f>& points, const Segment& line) {
    points.push_back(line.a);
    points.push_back(line.b);
}

inline Segment fitEdge(const cv::Mat& mask, const std::vector<cv::Point2f>& endpoints,
                       cv::Point2f preferredDirection) {
    if (endpoints.empty()) throw std::runtime_error("A required straight edge was not detected.");
    cv::Vec4f fit;
    cv::fitLine(endpoints, fit, cv::DIST_L2, 0, 0.01, 0.01);

    // Use Canny pixels close to the Hough line to cover the actual length of the edge.
    const cv::Point2f coarseAxis(fit[0], fit[1]), coarseCenter(fit[2], fit[3]);
    std::vector<cv::Point> pixels;
    cv::findNonZero(mask, pixels);
    const double tolerance = std::clamp(std::min(mask.cols, mask.rows) * 0.006, 2.0, 6.0);
    std::vector<cv::Point2f> support;
    for (const auto& pixel : pixels) {
        const cv::Point2f point(pixel);
        const auto delta = point - coarseCenter;
        if (std::abs(delta.cross(coarseAxis)) <= tolerance) support.push_back(point);
    }
    if (support.size() < 2) throw std::runtime_error("Too few edge pixels for line fitting.");
    cv::fitLine(support, fit, cv::DIST_L2, 0, 0.01, 0.01);

    cv::Point2f axis(fit[0], fit[1]);
    if (axis.dot(preferredDirection) < 0) axis = -axis;
    const cv::Point2f center(fit[2], fit[3]);
    const auto projected = [&](cv::Point2f point) { return (point - center).dot(axis); };
    const auto [min, max] = std::minmax_element(support.begin(), support.end(),
        [&](cv::Point2f a, cv::Point2f b) { return projected(a) < projected(b); });
    return {center + axis * projected(*min), center + axis * projected(*max)};
}

struct Sides {
    Segment top, bottom;
};

inline Sides longSides(const cv::Mat& mask, const Candidates& candidates, cv::Point2f axis) {
    const cv::Point2f normal(-axis.y, axis.x);
    const auto center = centerOf(candidates.bounds);
    std::vector<cv::Point2f> upper, lower;
    for (const auto& line : candidates.lines) {
        if (std::abs(direction(line).dot(axis)) < 0.98f) continue;
        auto& side = (midpoint(line) - center).dot(normal) < 0 ? upper : lower;
        addEndpoints(side, line);
    }
    return {fitEdge(mask, upper, axis), fitEdge(mask, lower, axis)};
}

inline Segment rightEnd(const cv::Mat& mask, const Candidates& candidates, cv::Point2f axis) {
    const auto center = centerOf(candidates.bounds);
    std::vector<cv::Point2f> ends;
    for (const auto& line : candidates.lines) {
        if (std::abs(direction(line).dot(axis)) > 0.20f) continue;
        if ((midpoint(line) - center).dot(axis) > 0) addEndpoints(ends, line);
    }
    return fitEdge(mask, ends, {-axis.y, axis.x});
}

inline void draw(cv::Mat& image, Segment segment, int thickness) {
    cv::line(image, cv::Point(segment.a), cv::Point(segment.b), {0, 255, 255}, thickness, cv::LINE_AA);
}

inline void drawExtended(cv::Mat& image, const Segment& segment) {
    const auto axis = direction(segment);
    if (std::abs(axis.x) < 0.01f) throw std::runtime_error("Expected an approximately horizontal edge.");
    const auto yAt = [&](int x) { return segment.a.y + (x - segment.a.x) * axis.y / axis.x; };
    const int thickness = std::min(image.cols, image.rows) < 160 ? 1 : 2;
    draw(image, {{0.0f, yAt(0)}, {float(image.cols - 1), yAt(image.cols - 1)}}, thickness);
}

inline void print(const char* name, const Segment& segment) {
    std::cout << name << ": (" << cvRound(segment.a.x) << ", " << cvRound(segment.a.y)
              << ") -> (" << cvRound(segment.b.x) << ", " << cvRound(segment.b.y) << ")\n";
}

}
