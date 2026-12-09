# NanaZip Fluent — 现代化 UI 改造版

基于开源项目 **NanaZip**（7-Zip 核心）进行的全面 UI/UX 现代化升级版本。

> **核心设计方向**：**2345好压的经典高效布局 + Windows 11 Fluent Design 视觉风格 + NanaZip 原生功能架构**

---

## ✨ 主要特性

- **统一 Fluent Design 设计系统**：完整支持 Windows 11 浅色 / 深色模式自适应、DWM 原生圆角窗口与融合标题栏、ClearType 字体（`Microsoft YaHei UI` / `Segoe UI Variable Text`）及全 DPI 矢量图标（`Segoe Fluent Icons`）。
- **2345好压风格高效主窗口**：
  - 分组清晰的主工具栏（`添加`、`解压到`、`测试` | `复制`、`移动`、`删除`、`重命名`、`新建文件夹` | `信息`、`选项` | `双面板`），全部绑定原生功能。
  - 现代地址导航栏（`返回上一级`、`刷新`、路径下拉历史、`一键复制路径`）。
  - Windows 11 Explorer 风格文件列表（全行选中、双缓冲零闪烁、优化默认列宽不截断文件名与时间）。
  - 扁平现代状态栏与原生简体中文界面。
- **全功能对话框现代化**：压缩、解压、进度、密码、覆盖确认、错误消息、设置属性页与关于窗口统一应用 Windows 11 DWM 圆角与现代控件样式，并为密码框提供清晰中文引导提示。
- **合规单文件安装程序（`NanaZipSetup.exe`）**：
  - 独立目录安装（`C:\Program Files\NanaZip_Fluent`），**不覆盖系统原版 NanaZip**。
  - 独立「设置压缩文件关联」向导步骤（支持全部 14 种已实测格式：`ZIP`、`7Z`、`RAR`、`TAR`、`GZ`、`BZ2`、`XZ`、`ISO`、`CAB`、`WIM`、`ARJ`、`LZH`、`LZMA`、`ZST`）。
  - 严格遵守 Windows 10/11 默认应用安全机制，绝不篡改 `UserChoice`；安装完成页真实展示「已为默认应用」与「需在系统设置中手动确认」状态，并提供一键跳转 Windows 默认应用设置入口。
  - 内置干净卸载程序（`NanaZipSetup.exe --uninstall`），卸载时仅清理自身注册项。

---

## 📦 下载与安装

前往本仓库右侧 **[Releases](https://github.com/simple66666/NanaZip-Fluent/releases)** 页面下载：

1. **`NanaZipSetup.exe`**（推荐）：单文件图形化安装向导，支持自定义目录、桌面/开始菜单快捷方式、右键菜单及压缩文件关联设置，并支持从 Windows 设置中一键卸载。
2. **`NanaZip_Fluent_x64_TestRelease.zip`**：免安装便携版压缩包，解压后双击 `NanaZip.exe` 即可直接运行（内含一键安装/卸载 `.cmd` 脚本）。

---

## 🛠️ 从源码编译

环境要求：Visual Studio 2022 (MSVC v143, Desktop C++) + Windows SDK `10.0.22621.0`+

```cmd
:: 1. 编译 NanaZip 主程序与核心库 (Release|x64)
MSBuild NanaZip.UI.Classic\NanaZip.vcxproj -t:Restore;Build -p:Configuration=Release -p:Platform=x64 -p:PreferredToolArchitecture=x64 -p:NanaZipDisableModernProjectReference=true -m

:: 2. 编译命令行工具 (Release|x64)
MSBuild NanaZip.Universal\NanaZip.Universal.Console.vcxproj -t:Restore -p:Configuration=Release -p:Platform=x64 -p:PreferredToolArchitecture=x64 -p:NanaZipDisableModernProjectReference=true
MSBuild NanaZip.Universal\NanaZip.Universal.Console.vcxproj -t:Build -p:Configuration=Release -p:Platform=x64 -p:PreferredToolArchitecture=x64 -p:NanaZipDisableModernProjectReference=true -m

:: 3. 编译单文件安装程序 NanaZipSetup.exe
cd NanaZip.Setup
rc /nologo /fo NanaZipSetup.res NanaZipSetup.rc
cl /nologo /W4 /WX /O2 /MT /EHsc /utf-8 /std:c++20 /DUNICODE /D_UNICODE SetupMain.cpp FileAssociations.cpp NanaZipSetup.res /Fe:..\..\NanaZipSetup.exe /link /SUBSYSTEM:WINDOWS /MANIFEST:NO
```

---

## 📄 开源协议

本项目遵循原 NanaZip 项目的 [MIT License](License.md)。
