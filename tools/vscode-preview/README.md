# EMB_2D Live Preview

在 Windows x64 上安装 VSIX，使用 MinGW-w64 GCC（已验证 GCC 15）和 GNU ld。默认从 PATH 查找 gcc，也可以在 VS Code 用户设置中将 `emb2d.gccPath` 设为 gcc.exe 的完整路径。

## 使用

1. 在 VS Code 打开包含 `pc/` 和 `src/` 的工程根目录。预览会以当前用户权限编译并执行本地 C 程序，仅在信任的工程中使用。
2. 运行命令 **EMB_2D: 打开 PC 预览**，或点击 C 编辑器右上角的预览按钮。首次打开优先选择当前包含 `main()` 的 C 文件，否则使用 `pc/main.c`，再回退到找到的其他入口。无需先打开源文件。
3. 点击左上角的文件名切换入口。旁边的按钮可以打开入口源码。两种模式都会自动编译未保存的编辑内容。手动刷新或修改代码会重新启动页面。编译失败时保留上次成功的画面，点击错误位置可跳转到源码。
4. 面板默认自适应。用 Ctrl + 滚轮或加减号缩放，按 0 恢复原始尺寸，F 重新适应窗口，R 手动刷新。

## 交互与检查

**交互** 为默认模式。程序持续运行，画面上隐藏选择、取色和测距标记。点击或拖动 Bar 会在预览进程中修改它的 `value`，范围由 `min_value` 和 `max_value` 决定。程序自身也可以继续更新该值。操作不会写回源码。

Button 仅绘制普通和焦点样式。通过 `_->focused` 切换状态，使用 `_->focus` 设置背景色、边框和轮廓。预览中的鼠标操作不会改变按钮状态。

**检查** 保留切换时的画面，停止推进主循环和转发部件输入。修改代码后自动显示新程序的首帧。未改代码时切回交互会继续原来的程序。

- 移动指针查看像素坐标和 RGB565 数值。单击部件显示选框和宽高。靠近边缘时，橙色标注同时显示四边到父容器的非零距离。移出父容器或靠近屏幕边缘可测量到屏幕的距离。单位为设备像素。
- 双击 Bar 的填充区或未填充区查看 `tIndicator` 或 `tBackground`。Button 和 Container 支持双击背景和边框查看属性。局部选中时，可测量到所属部件的间距。按 Esc 返回上一级或取消选中。

## 编译与显示

扩展把工作区内的 C 源码、头文件和 `.inc`、`.inl` 文件复制到临时目录，用未保存的编辑器内容覆盖对应副本。GCC 按 C11 编译，强制包含 `pc/emb_2d_conf.h`。按顺序搜索 pc、src、examples/live-preview、工程根目录和 src 下的模块目录。GCC 生成的依赖表用于增量重编译。

预览自动链接扫描到的 C 文件，跳过其他入口、直接包含的 C 文件和 `src/platform/emb_2d_monitor.c`，使用 PC 版显示驱动。扫描会跳过隐藏目录、构建产物、tools、tests、tmp_ 开头的目录及 graphify-out。建议将页面和辅助文件放在 pc 下。生成的字体和图片可以作为独立 C 文件参与链接。预览有自己的构建流程，不读取 CMake 自定义编译选项。

程序应调用 `emb_2d_init()` 和 `emb_2d_monitor0_init()`。链接器包装调度函数，每次返回 FSM_OK 时读取帧缓冲和部件树，再等待下一步指令。交互模式空闲时约每 33 ms 请求一次调度，检查模式只在重新构建时请求首帧。等待程序出帧超过 2 秒会停止进程。预览占用标准输入传递指令，应用的 printf 输出转到标准错误。建议在 main 循环中调用调度函数，让回调数据在运行期间保持有效。main 返回的示例也会在退出前进入预览调度。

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
