# TrayNative 4.1

Windows 11 任务栏自动黑白图标，配合 TranslucentTB 的透明背景模式使用。主副屏单独判断，隐藏图标面板保持深色，电池图形跟随百分比前景色。

## 从源码构建

在 x64 Windows 的 PowerShell 中，从项目根目录运行以下命令。需要 Python、.NET Framework 4.x 和 Windows 桌面环境。

```powershell
python -m pip install --target native/tool ziglang==0.13.0
./native/build.ps1
./native/controller.ps1
```

将生成的 TrayNative41.exe 与 ThemeH.dll 放在同一可信目录运行。程序会通过 XAML Diagnostics 在 Explorer 中加载本机组件。退出会请求恢复原主题，DLL 在 Explorer 退出时卸载。未注册独立自启动。适配限制、测试方法及卸载说明见 [使用说明](native/README.md)。

本项目独立于 [TranslucentTB](https://github.com/TranslucentTB/TranslucentTB)。未包含上游程序或本机测试截图。
