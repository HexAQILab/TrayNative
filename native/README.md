# TrayNative 4.1 本机试用版

TrayNative41.exe 与 ThemeH.dll 需留在同一个可信本地目录。启动前退出旧版 TrayShade。右击应用托盘图标可选自动黑白、固定黑色、固定白色、恢复系统默认或退出并恢复。未注册开机启动。

通过 Windows XAML Diagnostics 在 Explorer 内为 SystemTrayFrameGrid 设置 RequestedTheme。没有替换商店文件或更改系统主题。每 650 毫秒采样每屏最多 560 × 36 像素。常驻时不保存截图，不提取图标，不创建图标覆盖层。控件每 400 毫秒检查模式变动。退出时请求还原原始主题。控制程序意外停止约 3 秒后组件会尝试恢复。组件仍会保留在 Explorer 内直到 Explorer 退出。如需完全卸载，先退出控制器，再正常注销并重新登录 Windows。回退可在退出后打开旧版 TrayShade31.exe。

本机主副屏托盘宽度实测为 347 和 80 个逻辑像素，按 155 分界。适配当前双屏底部布局。每屏只有一种前景色，混合背景按多数采样点判断。第三方位图自行决定颜色。系统更新、更改显示器布局、独占游戏和长期运行尚未验证。

源码为 Controller.cs 和 TrayTheme.cpp。项目根目录的 native/build.ps1 使用 Zig 0.13.0 编译原生组件，native/controller.ps1 调用 .NET Framework 编译器。已加载的 DLL 不能直接覆盖。退出控制器后可使用 --test 复测双屏黑白背景和恢复，--verify 在启动第六轮保存一次局部截图。native.log 的主题 1 为黑字，2 为白字，0 为默认。


## 4.1 托盘面板与电量条

使用 TrayNative41.exe 和 ThemeH.dll，旧版 TrayNative.exe 不包含这两个修复。仅切换可见托盘的内部布局主题。自动改色时将 OverflowRootGrid 设为深色。BatteryGlyphGrid 的两个文字图层复用 BatteryTextBlock 的前景色。恢复默认时尝试写回原画刷。电量百分比正常更新，原生充电与低电量提示色可能被统一前景色替代。已在本机 80% 电量下核对黑白底及展开面板，未验证低电量和充电状态变化。
