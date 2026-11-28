#include "Perspective.hpp"
#include <optional>

namespace {
std::optional<mv::Quad> findBookQuad(const cv::Mat& mask, double imageArea) {
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    std::sort(contours.begin(), contours.end(), [](const auto& a, const auto& b) {
        return cv::contourArea(a) > cv::contourArea(b);
    });
    for (size_t i = 0; i < std::min<size_t>(contours.size(), 10); ++i) {
        const auto& contour = contours[i];
        if (cv::contourArea(contour) < imageArea * 0.03) break;
        const double perimeter = cv::arcLength(contour, true);
        for (double epsilon : {0.02, 0.03, 0.04, 0.06}) {
            std::vector<cv::Point> approx;
            cv::approxPolyDP(contour, approx, epsilon * perimeter, true);
            if (approx.size() != 4) continue;
            const auto dims = cv::minAreaRect(approx).size;
            if (std::min(dims.width, dims.height) <= 0 ||
                std::max(dims.width, dims.height) / std::min(dims.width, dims.height) >= 3.5f) continue;
            const auto quad = mv::orderedQuad(approx);
            if (mv::validQuad(quad)) return quad;
        }
    }
    return {};
}
}

int wmain(int argc, wchar_t* argv[]) {
    return mv::start(argc, argv, [](const mv::Run& run) {
        const cv::Mat image = run.read(L"1.png");
        cv::Mat gray, denoised, grayEdges, hsv, blue, cleaned, blueEdges, edges;
        cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
        if (std::max(gray.cols, gray.rows) > 2000) cv::GaussianBlur(gray, denoised, {5, 5}, 0);
        else cv::bilateralFilter(gray, denoised, 9, 75, 75);
        cv::Canny(denoised, grayEdges, 40, 120);
        cv::cvtColor(image, hsv, cv::COLOR_BGR2HSV);
        cv::inRange(hsv, cv::Scalar(85, 40, 40), cv::Scalar(135, 255, 255), blue);
        const cv::Mat kernel = cv::Mat::ones(5, 5, CV_8U);
        cv::morphologyEx(blue, cleaned, cv::MORPH_OPEN, kernel);
        cv::morphologyEx(cleaned, cleaned, cv::MORPH_CLOSE, kernel);
        cv::Canny(cleaned, blueEdges, 50, 150);
        cv::bitwise_or(grayEdges, blueEdges, edges);
        cv::morphologyEx(edges, edges, cv::MORPH_CLOSE, cv::Mat::ones(3, 3, CV_8U));
        run.save("blue_mask.png", blue);
        run.save("combined_edges.png", edges);

        auto quad = findBookQuad(edges, static_cast<double>(image.total()));
        if (!quad) quad = findBookQuad(cleaned, static_cast<double>(image.total()));
        if (!quad) throw std::runtime_error("Could not locate the blue book.");
        const auto& q = *quad;
        const int width = static_cast<int>(std::max(cv::norm(q[1] - q[0]), cv::norm(q[2] - q[3])));
        const int height = static_cast<int>(std::max(cv::norm(q[3] - q[0]), cv::norm(q[2] - q[1])));
        const auto corrected = mv::rectify(image, q, {width, height});
        run.save("corners.png", mv::drawQuad(image, q));
        run.save("cropped_image.png", corrected);
        const auto comparison = mv::strip({image, blue, corrected}, 500);
        run.save("result_comparison.png", comparison);
        std::cout << "Corrected book: " << width << " x " << height << '\n';
        run.show("Book correction | original / blue mask / crop", comparison);
    });
}
