#include "ExerciseIO.hpp"  // 共用的参数、读图、保存和显示工具。
#include "GammaMath.hpp"  // 两种方法使用同一条 Gamma 公式。

namespace {  // 花括号内的函数只在这个 .cpp 文件里使用。

// 方法一：扫描每行像素，直接对每个颜色分量执行幂运算。
cv::Mat correctByPixel(const cv::Mat& image, double gamma) {
    cv::Mat result(image.size(), image.type());  // 结果和原图的宽、高、类型相同。
    for (int y = 0; y < image.rows; ++y) {
        const cv::Vec3b* srcRow = image.ptr<cv::Vec3b>(y);  // 取原图第 y 行的首像素指针。
        cv::Vec3b* dstRow = result.ptr<cv::Vec3b>(y);  // 取结果第 y 行，可修改。
        for (int x = 0; x < image.cols; ++x) {
            // Vec3b 相当于 unsigned char pixel[3]，下标 0、1、2 对应 B、G、R。
            for (int channel = 0; channel < 3; ++channel) {
                dstRow[x][channel] = gamma_math::correctValue(srcRow[x][channel], gamma);
            }
        }
    }
    return result;  // 返回逐像素计算得到的新图。
}

void runExercise(const mv::Run& run) {  // 只读引用类似 C 的 const struct Run*。
    const cv::Mat input = run.read(L"1.png");  // 默认素材复制在 exe 旁边的 assets 目录。
    const cv::Mat perPixel = correctByPixel(input, run.gamma);
    const cv::Mat lookup = gamma_math::applyTable(input, run.gamma);  // 方法二：查 256 项表。

    // NORM_INF 返回所有像素、所有通道的最大绝对差；等于 0 代表两张图逐值相同。
    const double maxDifference = cv::norm(perPixel, lookup, cv::NORM_INF);
    std::cout << "Gamma: " << run.gamma << "\nMaximum absolute difference: " << maxDifference << '\n';
    if (maxDifference != 0.0) {
        throw std::runtime_error("Direct calculation and the lookup table gave different results.");
    }

    run.save("gamma_per_pixel.png", perPixel);
    run.save("gamma_lookup.png", lookup);
    // 大括号构成两个列表，图片和标题按同一顺序排列。
    const cv::Mat panel = mv::comparison({input, perPixel, lookup}, {"Original", "Per pixel", "Lookup table"}, 315);
    run.save("comparison.png", panel);
    run.show("Week 11 exercise 1 | Gamma methods", panel);
}
}  // 本文件的私有函数到这里结束。

// wmain 是 Windows 版 main，argv 使用宽字符，允许命令行图片路径含中文。
int wmain(int argc, wchar_t* argv[]) {
    return mv::start(argc, argv, 0.55, true, runExercise);  // 0.55 提亮暗部，true 开放 --gamma。
}
