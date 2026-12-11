# 第11周实验2：三通道直方图均衡

拆分 B、G、R 三个通道，分别均衡后合并。

输出依然是三通道图像。B、G、R 各自按本通道的直方图重新分配像素值，所以颜色比例可能改变。对比图中原图在左，均衡结果在右。

先读 `ColorHistogramEqualization/main.cpp` 的 `equalizeColor`。对应的三步是 `split` 拆分、`equalizeHist` 逐通道均衡、`merge` 合并。

![原图与运行结果对比](Results/comparison.png)

打开 [16_ColorHistogramEqualization.sln](16_ColorHistogramEqualization.sln)，选择 `Debug | x64` 或 `Release | x64`，按 F5。需要 VS2022 的 C++ 桌面开发组件和 OpenCV 5.0.0。安装路径不同可调整 `OpenCV_Config` 两张属性表中的 `OpenCVRoot`。

`--input` 可以换图，`--output` 指定保存目录，`--headless` 只保存图片。结果文件也可以直接在 [Results](Results/) 中查看。Windows 路径含空格时请用双引号括住。
