#include "Perspective.hpp"
#include <optional>

namespace {
std::array<std::optional<cv::Point2f>, 4> scanCorners(const cv::Mat& mask, int margin) {
    std::array<std::optional<cv::Point2f>, 4> found{};
    const int w = mask.cols, h = mask.rows;
    // Keep the same scan order as the Python version for each corner.
    auto scan = [&](int index, int start, int end, int step, bool outerIsRow) {
        const bool reverseInner = index >= 2;
        const int innerSize = outerIsRow ? w : h;
        const int innerStart = reverseInner ? innerSize - margin - 1 : margin;
        const int innerEnd = reverseInner ? margin : innerSize - margin;
        const int innerStep = reverseInner ? -1 : 1;
        for (int a = start; a != end; a += step) {
            for (int b = innerStart; b != innerEnd; b += innerStep) {
                const int x = outerIsRow ? b : a, y = outerIsRow ? a : b;
                if (mask.at<unsigned char>(y, x) < 127) {
                    found[index] = cv::Point2f(float(x), float(y));
                    return;
                }
            }
        }
    };
    if (2 * margin + 1 >= std::min(w, h)) return found;
    scan(0, margin, h, 1, true);
    scan(1, w - margin - 1, margin, -1, false);
    scan(2, h - margin - 1, margin, -1, true);
    scan(3, margin, w - margin, 1, false);
    return found;
}
}

int wmain(int argc, wchar_t* argv[]) {
    return mv::start(argc, argv, [](const mv::Run& run) {
        const cv::Mat image = run.read(L"1.png");
        cv::Mat gray, binary;
        cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
        cv::threshold(gray, binary, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
        const int margin = std::max(10, int(std::min(image.rows, image.cols) * 0.03));
        auto found = scanCorners(binary, margin);
        if (std::any_of(found.begin(), found.end(), [](const auto& item) { return !item; })) {
            const auto retry = scanCorners(binary, 5);
            for (size_t i = 0; i < found.size(); ++i) if (retry[i]) found[i] = retry[i];
        }
        mv::Quad corners{};
        for (size_t i = 0; i < corners.size(); ++i) {
            if (!found[i]) throw std::runtime_error("Could not find four corners.");
            corners[i] = *found[i];
        }
        const auto corrected = mv::rectify(image, corners, image.size());
        run.save("binary.png", binary);
        run.save("corners.png", mv::drawQuad(image, corners));
        run.save("corrected_output.png", corrected);
        const auto comparison = mv::strip({image, corrected});
        run.save("comparison_output.png", comparison);
        std::cout << "Corrected image: " << corrected.cols << " x " << corrected.rows << '\n';
        run.show("Perspective correction | original / corrected", comparison);
    });
}
