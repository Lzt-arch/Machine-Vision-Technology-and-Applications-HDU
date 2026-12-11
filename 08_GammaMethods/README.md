# 第11周实验1：Gamma 矫正的两种实现

逐像素计算并用 256 项查表实现 Gamma 矫正。

默认 `gamma=0.55`。左边是原图，中间逐像素计算，右边查表。两种方法使用相同的公式和取整规则，程序测得像素最大绝对差为 **0**。

先读 `GammaMethods/main.cpp` 的 `correctByPixel`，它用三个嵌套循环访问行、列和颜色通道。再读 `GammaMath.hpp` 的 `makeTable`，看同一条公式怎样只计算 256 次。

![原图与运行结果对比](Results/comparison.png)

打开 [15_GammaMethods.sln](15_GammaMethods.sln)，选择 `Debug | x64` 或 `Release | x64`，按 F5。需要 VS2022 的 C++ 桌面开发组件和 OpenCV 5.0.0。安装路径不同可调整 `OpenCV_Config` 两张属性表中的 `OpenCVRoot`。

`--input` 可以换图，`--output` 指定保存目录，`--headless` 只保存图片。结果文件也可以直接在 [Results](Results/) 中查看。Windows 路径含空格时请用双引号括住。
