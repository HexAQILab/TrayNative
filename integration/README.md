# TranslucentTB 集成开发版

## 源码补丁

基于 [上游 release 快照](https://github.com/TranslucentTB/TranslucentTB/tree/62276f0d1b43be03ada0ae90063f2cb95a74c2f3)。使用包含子模块的干净上游源码副本。运行 `python integration/apply.py work/ttb`，其中 work/ttb 是该副本目录。按上游 Visual Studio 构建说明一起编译主程序和 ExplorerTAP。上游许可及分发要求仍适用。不要覆盖 WindowsApps 中签名的文件。

主程序管理采样线程，复用固定大小位图。ExplorerTAP 使用已有 XAML 回调和 4.1 控件改色逻辑，通过会话内共享内存接收两个主题值和心跳。退出主循环先释放采样器。补丁不启动独立控制器，不创建第二个托盘图标，也不注册启动项。仅提供自动模式，请先退出其他版本。

本机已在两个目标源文件上验证补丁，两个生成头文件通过 x64 对象编译。采样程序通过阈值测试，并使用已运行的 4.1 原生组件完成双屏采样和退出清零测试。未完成完整上游解决方案编译、安装及开机登录测试。

## 商店版过渡方案

按根目录说明构建 ThemeH.dll，再在项目根目录运行 `./integration/store.ps1`。先运行 TranslucentTB，退出其他 TrayNative 控制器，双击 native/TrayNativeStore.exe。该模式有独立后台进程，无托盘菜单，跟随本次 TranslucentTB 退出。未设置自启动，下次登录或重启主程序后需要重新启动过渡版。

运行 `./native/TrayNativeStore.exe --stop` 可停止并请求恢复原配色。需要旧菜单时再打开 native/TrayNative41.exe。DLL 在 Explorer 退出时卸载。双屏、混合背景和电量提示色限制见 native/README.md。

## 局部验证

使用 Zig 0.13.0 编译 integration/test.cpp，链接 user32 和 gdi32。不带参数运行阈值测试。--live 需要当前登录会话已加载 ThemeH.dll 并关闭其他控制器。短测验证新采样器与 4.1 组件的通信，无法替代完整集成测试。
