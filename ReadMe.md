# NanaZip 现代版（NanaZip Fluent）

基于开源压缩软件 **NanaZip（7-Zip 核心）** 打造的 Windows 11 现代化界面版本。

> **设计理念**：**2345好压的经典高效布局 + Windows 11 Fluent Design 现代视觉风格 + NanaZip 原生全功能架构**

---

## 一、核心亮点

### 1. Windows 11 Fluent 视觉 + 2345好压经典布局
- **明暗主题自适应**：自动跟随 Windows 11 系统浅色/深色模式，原生 DWM 圆角窗口与融合标题栏，保留 Windows 原生分屏、缩放与快捷键操作。
- **一目了然的主工具栏**：采用 2345好压熟悉的“图标居上 + 中文标签居下”分组布局，全部绑定 NanaZip 原生功能，无任何假按钮：
  - **压缩与解压**：`添加`、`解压到`、`测试`
  - **文件操作**：`复制`、`移动`、`删除`、`重命名`、`新建文件夹`
  - **信息与视图**：`信息`、`选项`、`双面板（F9）`
- **现代地址导航栏**：内置 `返回上一级`、`刷新`、目录/压缩包历史下拉导航，以及 `一键复制路径` 按钮。
- **清晰易读的文件列表**：采用 Windows 11 文件资源管理器风格（全行选中、双缓冲无闪烁），优化默认名称与时间列宽，长文件名和日期不再被截断。
- **原生简体中文界面**：菜单栏、工具栏、列表列标题、状态栏与所有功能对话框均为完整简体中文。

### 2. 全功能对话框统一升级
- 压缩对话框、解压对话框、进度窗口、密码窗口、覆盖确认、错误提示、设置属性页与关于窗口均统一升级为 Windows 11 圆角标题栏、`Microsoft YaHei UI` ClearType 字体及现代控件样式。
- 为压缩密码、解压密码、密码弹窗增加清晰的中文引导占位提示。

### 3. 单文件图形化安装程序（`NanaZipSetup.exe`）
- **独立安装，安全不覆盖**：默认安装到 `C:\Program Files\NanaZip_Fluent`，不会覆盖电脑中已安装的原版 NanaZip 或 7-Zip。
- **独立「设置压缩文件关联」向导步骤**：支持全部 14 种已实测格式（`ZIP`、`7Z`、`RAR`、`TAR`、`GZ`、`BZ2`、`XZ`、`ISO`、`CAB`、`WIM`、`ARJ`、`LZH`、`LZMA`、`ZST`），支持一键全选、取消全选与升级保留上次选择。
- **严格遵守 Windows 10/11 默认应用安全机制**：不强行篡改受保护的 `UserChoice` 注册表；安装完成页真实展示「已由用户设为默认」与「需在系统设置中手动确认」状态，并提供一键跳转 Windows 默认应用设置入口。
- **内置干净卸载**：支持从「Windows 设置 → 应用」或开始菜单一键卸载，仅清理自身注册项，不破坏其他软件。

---

## 二、界面预览

### 1. 主窗口（2345好压经典布局 + Windows 11 Fluent 风格）
![主窗口界面](Docs/Screenshots/main_window.png)

### 2. 压缩包内部浏览（500 文件压缩包流畅展示）
![压缩包浏览界面](Docs/Screenshots/archive_browse.png)

### 3. 现代化压缩与解压对话框
| 添加到压缩包 | 提取压缩包 |
|---|---|
| ![压缩对话框](Docs/Screenshots/compress_dialog.png) | ![解压对话框](Docs/Screenshots/extract_dialog.png) |

### 4. 单文件安装程序 — 压缩文件关联向导与状态报告
| 设置压缩文件关联 | 安装完成与关联状态 |
|---|---|
| ![安装向导文件关联](Docs/Screenshots/setup_associations.png) | ![安装完成状态报告](Docs/Screenshots/setup_finish.png) |

---

## 三、下载与安装

前往右侧 **[Releases 发布页](https://github.com/simple66666/NanaZip-Fluent/releases/latest)** 下载：

| 文件 | 说明 |
|---|---|
| **[`NanaZipSetup.exe`](https://github.com/simple66666/NanaZip-Fluent/releases/download/v1.0.0-fluent/NanaZipSetup.exe)** | **推荐下载**。单文件安装向导，支持自定义安装目录、桌面与开始菜单快捷方式、右键菜单、压缩文件关联设置及一键卸载。 |
| **[`NanaZip_Fluent_x64_TestRelease.zip`](https://github.com/simple66666/NanaZip-Fluent/releases/download/v1.0.0-fluent/NanaZip_Fluent_x64_TestRelease.zip)** | 免安装便携版压缩包，解压后直接双击 `NanaZip.exe` 即可使用（内含一键安装/卸载脚本）。 |

---

## 四、从源码编译

本机环境要求：**Visual Studio 2022（桌面 C++ v143）** + **Windows SDK 10.0.22621.0 及以上**

```cmd
:: 1. 编译主程序与核心编解码库（Release|x64）
MSBuild NanaZip.UI.Classic\NanaZip.vcxproj -t:Restore;Build -p:Configuration=Release -p:Platform=x64 -p:PreferredToolArchitecture=x64 -p:NanaZipDisableModernProjectReference=true -m

:: 2. 编译命令行工具（Release|x64）
MSBuild NanaZip.Universal\NanaZip.Universal.Console.vcxproj -t:Restore -p:Configuration=Release -p:Platform=x64 -p:PreferredToolArchitecture=x64 -p:NanaZipDisableModernProjectReference=true
MSBuild NanaZip.Universal\NanaZip.Universal.Console.vcxproj -t:Build -p:Configuration=Release -p:Platform=x64 -p:PreferredToolArchitecture=x64 -p:NanaZipDisableModernProjectReference=true -m

:: 3. 编译单文件安装程序 NanaZipSetup.exe
cd NanaZip.Setup
rc /nologo /fo NanaZipSetup.res NanaZipSetup.rc
cl /nologo /W4 /WX /O2 /MT /EHsc /utf-8 /std:c++20 /DUNICODE /D_UNICODE SetupMain.cpp FileAssociations.cpp NanaZipSetup.res /Fe:..\..\NanaZipSetup.exe /link /SUBSYSTEM:WINDOWS /MANIFEST:NO
```

---

## 五、致谢与开源协议

- 感谢 [M2-Team/NanaZip](https://github.com/M2Team/NanaZip) 与 7-Zip 开源社区。
- 本项目沿用原项目的 [MIT 开源协议](License.md)。
