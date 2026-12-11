# 第11周实验3：用 Gamma 矫正找隐藏文字

通过 Gamma 矫正提亮暗部，找出课件原图里的文字。

默认使用课件第 5 页的完整原图 `week11_dark.jpg`。设 `gamma=0.25`，画面右侧能读出 **“李竹老师超级帅”**。下面的局部图直接从矫正结果裁出并放大 3 倍。

![暗部文字局部放大](Results/text_detail.png)

先读 `GammaCorrection/main.cpp`，再到 `GammaMath.hpp` 看像素归一化、幂运算和查表。可以在 VS 调试命令参数里填 `--gamma 1` 观察不提亮的效果，再用 `--gamma 0.25` 对照。

![原图与运行结果对比](Results/comparison.png)

打开 [08_GammaCorrection.sln](08_GammaCorrection.sln)，选择 `Debug | x64` 或 `Release | x64`，按 F5。需要 VS2022 的 C++ 桌面开发组件和 OpenCV 5.0.0。安装路径不同可调整 `OpenCV_Config` 两张属性表中的 `OpenCVRoot`。

`--input` 可以换图，`--output` 指定保存目录，`--headless` 只保存图片。结果文件也可以直接在 [Results](Results/) 中查看。Windows 路径含空格时请用双引号括住。
