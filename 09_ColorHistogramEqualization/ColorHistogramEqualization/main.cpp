#include "ExerciseIO.hpp"  // 提供读图、运行参数、保存和显示工具。
#include <array>  // std::array 和 C 的定长数组用途相近。

namespace {  // 以下内容只供本 .cpp 文件使用。

// 对单通道图像做直方图均衡。split 后的每张图都符合 equalizeHist 的输入要求。
cv::Mat equalizeColor(const cv::Mat& input) {
    std::vector<cv::Mat> bgr;  // 这个列表将保存拆出的三张单通道图。
    cv::split(input, bgr);  // OpenCV 默认的顺序是 B（蓝）、G（绿）、R（红）。
    for (std::size_t i = 0; i < bgr.size(); ++i) {
        cv::Mat equalized;  // 为当前通道的输出准备一个 Mat。
        cv::equalizeHist(bgr[i], equalized);  // 根据本通道的灰度分布重新分配 0..255。
        bgr[i] = equalized;  // 把这一项替换成均衡后的单通道图。
    }

    cv::Mat result;
    cv::merge(bgr, result);  // 按原来的顺序把三个通道拼成一张彩色图。
    return result;
}

void runExercise(const mv::Run& run) {
    const cv::Mat input = run.read(L"1.png");
    const cv::Mat result = equalizeColor(input);

    // mean 返回每个通道的平均值，方便观察三通道均衡前后的变化。
    const cv::Scalar before = cv::mean(input);
    const cv::Scalar after = cv::mean(result);
    const std::array<const char*, 3> channelNames = {"B", "G", "R"};  // 类似 C 的三项字符串数组。
    std::cout << "Input channels: " << input.channels() << "\nOutput channels: " << result.channels() << '\n';
    for (int i = 0; i < 3; ++i) {
        std::cout << channelNames[i] << " mean: " << before[i] << " -> " << after[i] << '\n';
    }

    run.save("equalized_bgr.png", result);  // 保存完整的三通道结果。
    const cv::Mat panel = mv::comparison({input, result}, {"Original", "BGR channels equalized"});
    run.save("comparison.png", panel);
    run.show("Week 11 exercise 2 | Color histogram equalization", panel);
}
}  // 本文件的私有函数到这里结束。

// Windows 入口使用宽字符参数，和 C 的 main(argc, argv) 用法相近。
int wmain(int argc, wchar_t* argv[]) {
    return mv::start(argc, argv, 1.0, false, runExercise);  // false 表示这个实验没有 --gamma 选项。
}
