# EMB_2D Live Preview

在 Windows x64 上安装 VSIX，使用 MinGW-w64 GCC（已验证 GCC 15）和 GNU ld。默认从 PATH 查找 gcc，也可以在 VS Code 用户设置中将 `emb2d.gccPath` 设为 gcc.exe 的完整路径。

## 使用

1. 在 VS Code 打开包含 `pc/` 和 `src/` 的工程根目录。预览会以当前用户权限编译并执行本地 C 程序，仅在信任的工程中使用。
2. 运行命令 **EMB_2D: 打开实时预览**，或点击 C 编辑器右上角的预览按钮。首次打开优先选择当前包含 `main()` 的 C 文件，否则使用 `pc/main.c`，再回退到找到的其他入口。无需先打开源文件。
3. 点击左上角的文件名切换入口。旁边的按钮可以打开入口源码。编辑头文件或其他文件时预览保持在已选页面。点击“实时”可暂停自动编译，点击刷新按钮或按 R 手动运行。
4. 面板默认自适应。用 Ctrl + 滚轮或加减号缩放，按 0 恢复原始尺寸，F 重新适应窗口。指向画面可查看像素坐标和 RGB565 数值。
5. 点击部件显示蓝色选框和实际宽高。指针移向任一边缘时，橙色实线和数字同时显示上、下、左、右四边到父容器的距离，蓝色外框标出测量范围。移出父容器或靠近屏幕边缘可测量到屏幕的距离。数值使用设备像素，与预览缩放无关。重叠时选中最上层部件，按 Esc 或点击空白处取消选中。
6. 双击 Bar 填充区查看 `tIndicator`，双击未填充区查看 `tBackground`。尺寸是当前值对应的可见段大小，填充颜色来自指示器，透明度和圆角沿用背景。Container 支持双击查看 `tBackground` 和 `tBorder`。局部选中时，移动鼠标到边缘可测量到所属部件的间距。单击部件或按 Esc 返回整体选框。
7. 编译失败时保留上次成功的画面。点击错误位置跳转到源码，也可查看 VS Code 的“问题”面板。

## 编译与显示

扩展把工作区内的 C 源码、头文件和 `.inc`、`.inl` 文件复制到临时目录，用未保存的编辑器内容覆盖对应副本。GCC 按 C11 编译，强制包含 `pc/emb_2d_conf.h`。按顺序搜索 pc、src、examples/live-preview、工程根目录和 src 下的模块目录。GCC 生成的依赖表用于增量重编译。

预览自动链接扫描到的 C 文件，跳过其他入口、直接包含的 C 文件和 `src/platform/emb_2d_monitor.c`，使用 PC 版显示驱动。扫描会跳过隐藏目录、构建产物、tools、tests、tmp_ 开头的目录及 graphify-out。建议将页面和辅助文件放在 pc 下。生成的字体和图片可以作为独立 C 文件参与链接。预览有自己的构建流程，不读取 CMake 自定义编译选项。

程序应调用 `emb_2d_init()` 和 `emb_2d_monitor0_init()`。链接器包装调度函数，在首次返回 FSM_OK 时读取 PC 帧缓冲并结束该次运行。如果 main 正常返回，预览会尝试补刷一帧。执行超过 2 秒仍未出帧时会停止进程。实时预览在编辑时重新运行程序，显示首帧，不连续播放动画。

## 构建扩展

使用 Node.js 20、npm 和上述编译工具，从仓库根目录运行

```powershell
powershell -ExecutionPolicy Bypass -File tools/vscode-preview/build.ps1 -Verify
```

VSIX 输出到 `tools/vscode-preview/dist/`。修改库、配置、字体或图片后无需重新打包扩展。

单独构建 PC 工程仍可运行

```powershell
cmake -S pc -B pc/build -G "MinGW Makefiles"
cmake --build pc/build
./pc/build/emb_2d_pc.exe
```
