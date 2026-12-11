#include "ExerciseIO.hpp"  // 提供图像读写、命令行参数及显示工具。
#include "GammaMath.hpp"  // 保留原工程的 Gamma 查表做法，公式放在这里复用。

namespace {  // 以下函数只在当前 .cpp 中使用。

void runExercise(const mv::Run& run) {
    const cv::Mat original = run.read(L"week11_dark.jpg");  // 用课件内嵌的未修改原图。
    const cv::Mat corrected = gamma_math::applyTable(original, run.gamma);  // gamma < 1 会放大暗部差异。

    run.save("out.png", corrected);  // PNG 保留矫正后的像素，方便核对浅色文字。
    const std::string gammaText = cv::format("Gamma %.3g", run.gamma);  // 类似 sprintf，得到窗口标题字符串。
    const cv::Mat panel = mv::comparison({original, corrected}, {"Original", gammaText});
    run.save("comparison.png", panel);

    if (run.input.empty() && original.cols == 1281 && original.rows == 720) {
        // 课件图中文字在画面的右侧。参数依次是左上角 x、y、宽度、高度，单位都是像素。
        const cv::Rect textArea(873, 270, 309, 53);
        const cv::Mat crop = corrected(textArea);  // 从已矫正的图中取这一块，只用于放大预览。
        cv::Mat detail;
        cv::resize(crop, detail, cv::Size(), 3.0, 3.0, cv::INTER_CUBIC);  // 横向和纵向都放大 3 倍。
        run.save("text_detail.png", detail);
        std::cout << "Text detail: text_detail.png (right side, 3x zoom)\n";
    }

    std::cout << "Gamma: " << run.gamma << '\n';  // 便于更换参数时记录结果。
    run.show("Week 11 exercise 3 | Hidden text", panel);  // 左侧原图，右侧 Gamma 矫正结果。
}
}  // 本文件的私有函数到这里结束。

// wchar_t 是宽字符，argv 是宽字符串数组，Windows 中文路径可以直接作为命令行参数。
int wmain(int argc, wchar_t* argv[]) {
    return mv::start(argc, argv, 0.25, true, runExercise);  // 默认 0.25，试过原图能读出暗部文字。
}
