#pragma once  // 每个编译单元只加载一次本头文件。
#include <opencv2/core.hpp>  // 提供 Mat、LUT 和 saturate_cast。
#include <cmath>  // 提供 pow 幂函数。

namespace gamma_math {  // 实验一和实验三使用同一条 Gamma 公式。

inline unsigned char correctValue(unsigned char intensity, double gamma) {
    const double input = intensity / 255.0;  // 例：灰度 64 归一化后约为 0.251。
    const double output = std::pow(input, gamma);  // 按课件公式算 Output = Input 的 gamma 次方。
    return cv::saturate_cast<unsigned char>(output * 255.0);  // 四舍五入并限制到 0..255。
}

inline cv::Mat makeTable(double gamma) {
    cv::Mat table(1, 256, CV_8UC1);  // 创建一行 256 列的 8 位单通道表。
    for (int i = 0; i < table.cols; ++i) {  // i 依次代表 0 到 255 的每种输入值。
        // at<T>(行, 列) 类似二维数组下标。T 要和表里每格的数据类型匹配。
        table.at<unsigned char>(0, i) = correctValue(static_cast<unsigned char>(i), gamma);
    }
    return table;  // 返回已经填好的表。
}

inline cv::Mat applyTable(const cv::Mat& image, double gamma) {
    const cv::Mat table = makeTable(gamma);  // 同一份表可用于 B、G、R 三个通道。
    cv::Mat corrected;
    cv::LUT(image, table, corrected);  // 每个通道值 v 被替换成 table[v]。
    return corrected;
}

}  // namespace gamma_math
