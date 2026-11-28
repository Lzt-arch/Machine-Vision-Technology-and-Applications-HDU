# 实验 10：霍夫直线检测（课堂练习 3）

提取 Canny 边缘，将工件的两条外侧长边用黄色延伸到图像左右边界。

## 运行结果

![霍夫直线检测结果图](Results/comparison.png)

[Canny 边缘图](Results/edge.jpg) · [黄色延长线图](Results/end.jpg)

[查看运行输出](Results/运行结果.txt)

## 如何运行

用 VS2022 打开 [10_HoughLineDetection.sln](10_HoughLineDetection.sln)，选择 `Debug | x64` 或 `Release | x64`，按 F5。需要安装 C++ 桌面开发组件和 OpenCV 5.0.0。如果 OpenCV 安装路径不同，修改 `OpenCV_Config` 中两张属性表的 `OpenCVRoot`。

默认使用 `assets/1.jpg`。项目也附带 `assets/workpiece_crop.jpg`，可在 VS 项目属性的调试命令参数中填 `--input "你的工程目录/HoughLineDetection/assets/workpiece_crop.jpg"` 测试裁剪图。
