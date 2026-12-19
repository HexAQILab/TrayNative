# TrayNative Portable 5.1

适配 Windows 11 x64 和 [TranslucentTB 2026.4 官方便携版](https://github.com/TranslucentTB/TranslucentTB/releases/tag/2026.4)。本方案保留官方文件签名，功能由一次性启动器和独立的原生 XAML 组件提供。它与 integration 目录下需要完整 Visual Studio 工具链的重编译方案分开使用。

## 安装和使用

1. 将官方 TranslucentTB-portable-x64.zip 解压到仅本人和管理员可写的本地目录。该版本压缩包 SHA-256 为 7c0007cc1a1a1f6a3124fee3551fc3653a301d3162aeba78ed9ecf4cdd16aea3。
2. 在本项目根目录按主说明安装 Zig 0.13.0，运行 ./portable/build.ps1，复制 work/StartTray.exe 和 work/TrayContrast51.dll 到便携版主程序旁边。可将旧版 settings.json 一并复制过去。
3. 退出旧的 TranslucentTB 和 TrayNative，运行 StartTray.exe。只给该入口设置一次登录启动。不要同时启用商店版或原版程序的自启动。
4. 从 TranslucentTB 托盘菜单退出即可停止采样并请求恢复配色。直接打开原版 EXE 不会初始化自动改色。资源管理器单独重启后可重新打开 StartTray.exe。错误码写入 start.log，2 表示等待超时，3 表示另一份主程序仍在运行，4 表示找不到桌面外壳，5 表示未收到组件心跳。

## 运行方式

启动器确认同目录 TranslucentTB 进程后，复用 4.1 的 XAML Diagnostics 方案，在 Explorer 中加载 TrayContrast51.dll，收到心跳后退出。组件验证主程序路径，后台线程每 650 毫秒采样两块屏幕右下角，不保存图像。退出主程序时停止采样，恢复默认主题。DLL、控件监听和等待线程会留在 Explorer 中直到 Explorer 退出。彻底移除时先退出主程序，取消快捷方式，正常注销再登录后再移除目录。

适配底部横向任务栏，主副屏按托盘宽度区分。混合背景、低电量提示色、休眠恢复、Explorer 重启和 Windows 版本变化仍需单独验证。启动器重复启动不会增加托盘常驻程序。此目录只提供源码，不包含官方发布包。
