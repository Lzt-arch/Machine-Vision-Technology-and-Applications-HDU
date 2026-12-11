#pragma once  // 同一个 .cpp 即使间接引用本头文件多次，也只处理一次。
#define WIN32_LEAN_AND_MEAN  // 只引入常用的 Windows 声明。
#define NOMINMAX  // 让 Windows 不定义 min/max 宏，以免与 C++ 函数冲突。
#include <Windows.h>  // 用 GetModuleFileNameW 找到 exe 的实际位置。
#include <opencv2/opencv.hpp>  // OpenCV 的图像、读写、处理和窗口函数。
#include <opencv2/core/utils/logger.hpp>  // 控制 OpenCV 日志输出。
#include <algorithm>  // std::min 和 std::max。
#include <cmath>  // std::isfinite。
#include <filesystem>  // 处理路径并创建目录。
#include <fstream>  // 以二进制方式打开输入和输出文件。
#include <iostream>  // std::cout 和 std::cerr，类似 C 的标准输出和标准错误。
#include <iterator>  // 从输入流逐字节读取。
#include <stdexcept>  // 用 std::runtime_error 表示运行中的错误。
#include <string>  // C++ 的字符串对象。
#include <vector>  // C++ 的可变长数组。

namespace mv {  // 工程共用的工具函数，都通过 mv::函数名 使用。
namespace fs = std::filesystem;  // 给长名字起个短别名。

inline fs::path executableDir() {
    std::wstring buffer(32768, L'\0');  // 先准备宽字符缓冲区，可容纳中文路径。
    const DWORD capacity = static_cast<DWORD>(buffer.size());  // 转成 Windows API 要求的整数类型。
    const DWORD length = GetModuleFileNameW(nullptr, buffer.data(), capacity);  // 读当前 exe 的完整路径。
    if (length == 0 || length >= capacity) {  // 0 表示失败，长度达到容量表示结果可能不完整。
        throw std::runtime_error("Could not locate the executable directory.");
    }
    buffer.resize(length);  // 去掉缓冲区尾部没有写入的字符。
    return fs::path(buffer).parent_path();  // 只取目录，去掉 exe 文件名。
}

struct Run {  // 和 C 的 struct 类似，但这里还可以有构造函数及成员函数。
    fs::path input;  // 用户指定的图片路径，默认为空。
    fs::path assets;  // exe 旁边的素材目录。
    fs::path output;  // 输出目录，可由命令行覆盖。
    bool headless = false;  // true 时只保存结果，不弹出图像窗口。
    double gamma;  // 初始值由各实验传入，也可用 --gamma 修改。

    // 结构体创建时运行。冒号后的 gamma(defaultGamma) 会直接给成员 gamma 赋初值。
    Run(int argc, wchar_t* argv[], double defaultGamma, bool useGamma) : gamma(defaultGamma) {
        const fs::path base = executableDir();  // 锚定 exe 位置，不依赖从哪个目录启动。
        assets = base / "assets";  // fs::path 的 / 是拼接路径。
        output = base / "Results";
        for (int i = 1; i < argc; ++i) {  // argv[0] 是程序名，实际选项从 1 开始。
            const std::wstring arg = argv[i];  // 用宽字符串接收参数。
            if (arg == L"--headless") {  // L 前缀表示宽字符串。
                headless = true;
                continue;  // 这个开关后面没有值，直接读下一项。
            }

            const bool gammaOption = useGamma && arg == L"--gamma";  // 均衡实验没有 gamma 参数。
            if (arg != L"--input" && arg != L"--output" && !gammaOption) {
                throw std::runtime_error("Unknown option. Use --input, --output, --headless or, for gamma exercises, --gamma.");
            }
            ++i;  // 移到选项对应的下一个字符串。
            if (i >= argc) {
                throw std::runtime_error("Missing value after an option.");
            }

            if (arg == L"--input") {
                input = argv[i];
            } else if (arg == L"--output") {
                output = argv[i];
            } else {
                const std::wstring value = argv[i];
                std::size_t used = 0;  // stod 把实际读了多少个字符写到这里。
                gamma = std::stod(value, &used);  // &used 是 C 里熟悉的取地址。
                if (used != value.size() || !std::isfinite(gamma) || gamma <= 0.0) {
                    throw std::runtime_error("Gamma must be a finite positive number.");
                }
            }
        }
    }

    cv::Mat read(const wchar_t* defaultName) const {  // 函数末尾的 const 表示不会改动 Run 的成员。
        const fs::path path = input.empty() ? assets / defaultName : input;  // 指定了输入就优先用它。
        std::ifstream file(path, std::ios::binary);  // 类似 fopen(path, "rb")，支持 Windows 宽路径。
        if (!file) {
            throw std::runtime_error("Could not open the input image.");
        }
        const std::istreambuf_iterator<char> first(file);  // 指向输入流的第一个字节。
        const std::istreambuf_iterator<char> end;  // 默认构造的迭代器代表文件结束。
        const std::vector<unsigned char> bytes(first, end);  // 把两个位置之间的所有字节读进数组。
        if (bytes.empty()) {
            throw std::runtime_error("The input image is empty.");
        }
        const cv::Mat image = cv::imdecode(bytes, cv::IMREAD_COLOR);  // 解码为 8 位的 BGR 三通道图。
        if (image.empty()) {
            throw std::runtime_error("OpenCV could not decode the input image.");
        }
        return image;  // Mat 会自动管理图像内存，调用者不用 free。
    }

    void save(const char* name, const cv::Mat& image) const {  // const & 类似只读指针，省去图像复制。
        fs::create_directories(output);  // 目录已经存在时可直接继续。
        const fs::path path = output / name;
        std::vector<unsigned char> bytes;  // 编码后的 PNG 或 JPEG 字节会写到这里。
        if (!cv::imencode(path.extension().string(), image, bytes)) {
            throw std::runtime_error("OpenCV could not encode the output image.");
        }
        std::ofstream file(path, std::ios::binary);  // 类似 fopen(path, "wb")。
        // write 的参数类型是 const char*，这里只转换指针类型，字节内容保持原样。
        file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        file.close();  // 刷新缓冲区，随后也能检查关闭时发生的错误。
        if (!file) {
            throw std::runtime_error("Could not write the output image.");
        }
    }

    void show(const char* title, const cv::Mat& image) const {
        if (headless) return;  // 自动验证时可以不弹窗。
        cv::namedWindow(title, cv::WINDOW_NORMAL);  // 允许用户调整窗口大小。
        const double scale = std::min({1.0, 1250.0 / image.cols, 790.0 / image.rows});
        // 同时限制窗口宽和高，缩放时保持比例。cols 是宽，rows 是高。
        cv::resizeWindow(title, std::max(1, cvRound(image.cols * scale)),
                        std::max(1, cvRound(image.rows * scale)));
        cv::imshow(title, image);  // 送入图像，真正刷新窗口需要下面的 waitKey。
        while (cv::waitKey(50) < 0 && cv::getWindowProperty(title, cv::WND_PROP_VISIBLE) >= 1) {
            // 每隔约 50 ms 处理窗口事件。按键或关闭窗口都会跳出循环。
        }
        cv::destroyAllWindows();  // 释放 OpenCV 窗口。
    }
};

// 原图和结果都先缩到相同高度，再在每张图上方留出标题位置，最终保存成一张对比图。
inline cv::Mat comparison(const std::vector<cv::Mat>& images, const std::vector<std::string>& titles,
                          int height = 400) {
    if (images.empty() || images.size() != titles.size() || height <= 0) {
        throw std::runtime_error("Comparison images and titles do not match.");
    }

    std::vector<cv::Mat> panels;  // 保存每一张加好标题的小图。
    for (std::size_t i = 0; i < images.size(); ++i) {
        const cv::Mat& image = images[i];  // 引用原图，读取它的尺寸和像素。
        const double scale = static_cast<double>(height) / image.rows;  // 转 double 避免整数除法。
        const int width = std::max(1, cvRound(image.cols * scale));
        cv::Mat resized, panel;  // resized 存缩放图，panel 存加了标题栏的图。
        cv::resize(image, resized, cv::Size(width, height), 0, 0, cv::INTER_AREA);
        // 上面加 40 像素浅色标题栏，右侧加 4 像素间隔。
        cv::copyMakeBorder(resized, panel, 40, 0, 0, 4, cv::BORDER_CONSTANT, cv::Scalar(244, 244, 244));
        cv::putText(panel, titles[i], cv::Point(10, 27), cv::FONT_HERSHEY_SIMPLEX, 0.65,
                    cv::Scalar(30, 30, 30), 1, cv::LINE_AA);
        panels.push_back(panel);  // 把完成的小图追加到 vector。
    }

    cv::Mat joined;
    cv::hconcat(panels, joined);  // 把等高的面板横向拼接。
    return joined;
}

using Exercise = void (*)(const Run&);  // 类似 C 的函数指针，指向各工程里的实验函数。

inline int start(int argc, wchar_t* argv[], double defaultGamma, bool useGamma, Exercise exercise) {
    try {  // 运行期间的异常都在下面处理，避免一处失败后程序直接崩溃。
        cv::utils::logging::setLogLevel(cv::utils::logging::LOG_LEVEL_WARNING);
        const Run options(argc, argv, defaultGamma, useGamma);  // 先准备并检查运行参数。
        exercise(options);  // 再运行 main.cpp 传过来的那个函数。
        return 0;  // 与 C 一样，返回 0 代表成功。
    } catch (const std::exception& error) {  // 按引用接收异常，可以读取具体错误。
        std::cerr << error.what() << '\n';  // what() 是错误说明。
        return 1;  // 让调用者知道执行失败。
    }
}
}  // namespace mv
