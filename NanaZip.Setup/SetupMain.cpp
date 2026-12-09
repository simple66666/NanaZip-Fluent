/*
 * PROJECT:    NanaZip Fluent Setup
 * FILE:       SetupMain.cpp
 * PURPOSE:    Windows 11 Fluent Design Installer & Uninstaller for NanaZip Fluent
 *             Includes dedicated File Association wizard step & Windows 10/11 compliant status report.
 */

#include <Windows.h>
#include <CommCtrl.h>
#include <ShlObj.h>
#include <ShObjIdl_core.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <vssym32.h>
#include <tlhelp32.h>

#include <algorithm>
#include <cwctype>
#include <string>
#include <vector>

#include "FileAssociations.h"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif
#ifndef DWMWA_CAPTION_COLOR
#define DWMWA_CAPTION_COLOR 35
#endif
#ifndef DWMWA_TEXT_COLOR
#define DWMWA_TEXT_COLOR 36
#endif

#define IDI_SETUP_ICON   101
#define IDR_PAYLOAD_ZIP  201

namespace
{
    using namespace NanaZipSetup;

    constexpr const wchar_t* kSetupWindowClass = L"NanaZipFluentSetupWindow";

    // Control IDs
    enum ControlId
    {
        IDC_BTN_BACK = 1001,
        IDC_BTN_NEXT = 1002,
        IDC_BTN_CANCEL = 1003,

        // Page 0: Welcome & Options
        IDC_EDIT_DIR = 1101,
        IDC_BTN_BROWSE = 1102,
        IDC_CHK_SHORTCUTS = 1103,
        IDC_CHK_CONTEXTMENU = 1104,

        // Page 1: File Associations
        IDC_CHK_MASTER_DEFAULT = 1201,
        IDC_BTN_SELECT_ALL = 1202,
        IDC_BTN_DESELECT_ALL = 1203,
        IDC_CHK_FORMAT_BASE = 1300, // 1300..1319

        // Page 2: Installing
        IDC_PROGRESS_BAR = 1401,
        IDC_STATIC_PROGRESS = 1402,

        // Page 3: Finish & Association Report
        IDC_EDIT_REPORT = 1501,
        IDC_BTN_OPEN_SETTINGS = 1502,
        IDC_CHK_LAUNCH = 1503
    };

    struct SetupTheme
    {
        bool IsDark;
        COLORREF Bg;
        COLORREF CardBg;
        COLORREF FooterBg;
        COLORREF Border;
        COLORREF TextPrimary;
        COLORREF TextSecondary;
        COLORREF Accent;
        HBRUSH hBgBrush;
        HBRUSH hCardBrush;
        HBRUSH hFooterBrush;
    };

    struct SetupApp
    {
        HINSTANCE hInst = nullptr;
        HWND hWnd = nullptr;
        UINT dpi = 96;
        int currentPage = 0; // 0=Welcome, 1=Associations, 2=Installing, 3=Finish

        SetupTheme theme = {};
        HFONT hTitleFont = nullptr;
        HFONT hSubFont = nullptr;
        HFONT hBodyFont = nullptr;
        HFONT hBoldFont = nullptr;

        // State
        SavedSetupState savedState = {};
        std::wstring installDir;
        bool createShortcuts = true;
        bool addContextMenu = true;
        bool setAsDefaultEnabled = true;
        bool launchAfterFinish = true;
        std::vector<ArchiveFormatInfo> formats;
        std::vector<FormatStatusResult> assocReport;

        // Controls
        HWND hBtnBack = nullptr;
        HWND hBtnNext = nullptr;
        HWND hBtnCancel = nullptr;

        // Page 0
        HWND hEditDir = nullptr;
        HWND hBtnBrowse = nullptr;
        HWND hChkShortcuts = nullptr;
        HWND hChkContextMenu = nullptr;
        HWND hLblDir = nullptr;
        HWND hLblWelcomeDesc = nullptr;

        // Page 1
        HWND hChkMasterDefault = nullptr;
        HWND hBtnSelectAll = nullptr;
        HWND hBtnDeselectAll = nullptr;
        HWND hLblAssocNote = nullptr;
        std::vector<HWND> hFormatChecks;

        // Page 2
        HWND hProgressBar = nullptr;
        HWND hLblProgress = nullptr;

        // Page 3
        HWND hLblReportTitle = nullptr;
        HWND hEditReport = nullptr;
        HWND hBtnOpenSettings = nullptr;
        HWND hChkLaunch = nullptr;
    };

    SetupApp g_Setup;

    int S(int px)
    {
        return ::MulDiv(px, static_cast<int>(g_Setup.dpi), 96);
    }

    bool IsSystemDarkMode()
    {
        DWORD val = 1;
        DWORD sz = sizeof(val);
        if (ERROR_SUCCESS == ::RegGetValueW(
            HKEY_CURRENT_USER,
            L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
            L"AppsUseLightTheme",
            RRF_RT_REG_DWORD,
            nullptr,
            &val,
            &sz))
        {
            return val == 0;
        }
        return false;
    }

    void InitThemeAndFonts()
    {
        g_Setup.theme.IsDark = IsSystemDarkMode();
        if (!g_Setup.theme.IsDark)
        {
            g_Setup.theme.Bg = RGB(0xF3, 0xF3, 0xF3);
            g_Setup.theme.CardBg = RGB(0xFF, 0xFF, 0xFF);
            g_Setup.theme.FooterBg = RGB(0xEA, 0xEA, 0xEA);
            g_Setup.theme.Border = RGB(0xE0, 0xE0, 0xE0);
            g_Setup.theme.TextPrimary = RGB(0x1A, 0x1A, 0x1A);
            g_Setup.theme.TextSecondary = RGB(0x5C, 0x5C, 0x5C);
            g_Setup.theme.Accent = RGB(0x00, 0x67, 0xC0);
        }
        else
        {
            g_Setup.theme.Bg = RGB(0x20, 0x20, 0x20);
            g_Setup.theme.CardBg = RGB(0x28, 0x28, 0x28);
            g_Setup.theme.FooterBg = RGB(0x19, 0x19, 0x19);
            g_Setup.theme.Border = RGB(0x38, 0x38, 0x38);
            g_Setup.theme.TextPrimary = RGB(0xF5, 0xF5, 0xF5);
            g_Setup.theme.TextSecondary = RGB(0xB8, 0xB8, 0xB8);
            g_Setup.theme.Accent = RGB(0x60, 0xCD, 0xFF);
        }

        g_Setup.theme.hBgBrush = ::CreateSolidBrush(g_Setup.theme.Bg);
        g_Setup.theme.hCardBrush = ::CreateSolidBrush(g_Setup.theme.CardBg);
        g_Setup.theme.hFooterBrush = ::CreateSolidBrush(g_Setup.theme.FooterBg);

        auto MakeFont = [](int pt, int weight) -> HFONT
        {
            LOGFONTW lf = {};
            lf.lfHeight = -::MulDiv(pt, static_cast<int>(g_Setup.dpi), 72);
            lf.lfWeight = weight;
            lf.lfQuality = CLEARTYPE_QUALITY;
            lf.lfCharSet = DEFAULT_CHARSET;
            ::wcsncpy_s(lf.lfFaceName, L"Microsoft YaHei UI", _TRUNCATE);
            return ::CreateFontIndirectW(&lf);
        };

        g_Setup.hTitleFont = MakeFont(14, FW_SEMIBOLD);
        g_Setup.hSubFont = MakeFont(9, FW_NORMAL);
        g_Setup.hBodyFont = MakeFont(9, FW_NORMAL);
        g_Setup.hBoldFont = MakeFont(9, FW_SEMIBOLD);
    }

    void ApplyControlTheme(HWND hCtrl, bool isEdit = false)
    {
        if (!hCtrl) return;
        ::SendMessageW(hCtrl, WM_SETFONT, reinterpret_cast<WPARAM>(g_Setup.hBodyFont), TRUE);
        if (isEdit)
        {
            ::SetWindowTheme(hCtrl, g_Setup.theme.IsDark ? L"DarkMode_CFD" : L"CFD", nullptr);
        }
        else
        {
            ::SetWindowTheme(hCtrl, g_Setup.theme.IsDark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
        }
    }

    std::wstring GetDefaultInstallDir()
    {
        wchar_t pf[MAX_PATH] = {};
        if (SUCCEEDED(::SHGetFolderPathW(nullptr, CSIDL_PROGRAM_FILES, nullptr, 0, pf)))
        {
            return std::wstring(pf) + L"\\NanaZip_Fluent";
        }
        return L"C:\\Program Files\\NanaZip_Fluent";
    }

    bool SetRegSz(HKEY root, const wchar_t* key, const wchar_t* name, const std::wstring& val)
    {
        HKEY hKey = nullptr;
        if (ERROR_SUCCESS != ::RegCreateKeyExW(root, key, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &hKey, nullptr))
            return false;
        LONG rc = ::RegSetValueExW(
            hKey, name, 0, REG_SZ,
            reinterpret_cast<const BYTE*>(val.c_str()),
            static_cast<DWORD>((val.size() + 1) * sizeof(wchar_t)));
        ::RegCloseKey(hKey);
        return ERROR_SUCCESS == rc;
    }

    bool SetRegDw(HKEY root, const wchar_t* key, const wchar_t* name, DWORD val)
    {
        HKEY hKey = nullptr;
        if (ERROR_SUCCESS != ::RegCreateKeyExW(root, key, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &hKey, nullptr))
            return false;
        LONG rc = ::RegSetValueExW(hKey, name, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&val), sizeof(val));
        ::RegCloseKey(hKey);
        return ERROR_SUCCESS == rc;
    }

    bool CreateShortcutFile(
        const std::wstring& lnkPath,
        const std::wstring& targetPath,
        const std::wstring& args,
        const std::wstring& workDir,
        const std::wstring& desc,
        const std::wstring& iconPath)
    {
        IShellLinkW* psl = nullptr;
        if (FAILED(::CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&psl))))
            return false;

        psl->SetPath(targetPath.c_str());
        if (!args.empty()) psl->SetArguments(args.c_str());
        if (!workDir.empty()) psl->SetWorkingDirectory(workDir.c_str());
        if (!desc.empty()) psl->SetDescription(desc.c_str());
        if (!iconPath.empty()) psl->SetIconLocation(iconPath.c_str(), 0);

        IPersistFile* ppf = nullptr;
        bool ok = false;
        if (SUCCEEDED(psl->QueryInterface(IID_PPV_ARGS(&ppf))))
        {
            ok = SUCCEEDED(ppf->Save(lnkPath.c_str(), TRUE));
            ppf->Release();
        }
        psl->Release();
        return ok;
    }

    void TerminateRunningFromDir(const std::wstring& dir)
    {
        std::wstring lowerDir = dir;
        std::transform(lowerDir.begin(), lowerDir.end(), lowerDir.begin(), ::towlower);

        HANDLE snap = ::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return;

        PROCESSENTRY32W pe = {};
        pe.dwSize = sizeof(pe);
        if (::Process32FirstW(snap, &pe))
        {
            do
            {
                if (0 == ::_wcsicmp(pe.szExeFile, L"NanaZip.exe") ||
                    0 == ::_wcsicmp(pe.szExeFile, L"NanaZip.Universal.Windows.exe"))
                {
                    HANDLE hProc = ::OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_TERMINATE, FALSE, pe.th32ProcessID);
                    if (hProc)
                    {
                        wchar_t path[MAX_PATH] = {};
                        DWORD sz = MAX_PATH;
                        if (::QueryFullProcessImageNameW(hProc, 0, path, &sz))
                        {
                            std::wstring lowerPath = path;
                            std::transform(lowerPath.begin(), lowerPath.end(), lowerPath.begin(), ::towlower);
                            if (lowerPath.find(lowerDir) == 0)
                            {
                                ::TerminateProcess(hProc, 0);
                                ::WaitForSingleObject(hProc, 1500);
                            }
                        }
                        ::CloseHandle(hProc);
                    }
                }
            } while (::Process32NextW(snap, &pe));
        }
        ::CloseHandle(snap);
    }

    bool RunHiddenProcess(const std::wstring& cmdLine)
    {
        STARTUPINFOW si = {};
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;
        PROCESS_INFORMATION pi = {};
        std::wstring mutableCmd = cmdLine;
        if (!::CreateProcessW(nullptr, &mutableCmd[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi))
            return false;
        ::WaitForSingleObject(pi.hProcess, 60000);
        DWORD exitCode = 1;
        ::GetExitCodeProcess(pi.hProcess, &exitCode);
        ::CloseHandle(pi.hThread);
        ::CloseHandle(pi.hProcess);
        return exitCode == 0;
    }

    bool ExtractEmbeddedPayload(const std::wstring& targetDir)
    {
        ::SHCreateDirectoryExW(nullptr, targetDir.c_str(), nullptr);

        HRSRC hRes = ::FindResourceW(g_Setup.hInst, MAKEINTRESOURCEW(IDR_PAYLOAD_ZIP), RT_RCDATA);
        if (!hRes) return false;
        DWORD resSize = ::SizeofResource(g_Setup.hInst, hRes);
        HGLOBAL hMem = ::LoadResource(g_Setup.hInst, hRes);
        if (!hMem || resSize == 0) return false;
        const void* pData = ::LockResource(hMem);
        if (!pData) return false;

        wchar_t tempDir[MAX_PATH] = {};
        ::GetTempPathW(MAX_PATH, tempDir);
        std::wstring tempZip = std::wstring(tempDir) + L"NanaZipFluent_Payload.zip";

        HANDLE hFile = ::CreateFileW(tempZip.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hFile == INVALID_HANDLE_VALUE) return false;
        DWORD written = 0;
        BOOL wroteOk = ::WriteFile(hFile, pData, resSize, &written, nullptr);
        ::CloseHandle(hFile);
        if (!wroteOk || written != resSize)
        {
            ::DeleteFileW(tempZip.c_str());
            return false;
        }

        // Use Windows 11 built-in tar.exe (instant, no PowerShell window)
        std::wstring tarCmd = L"tar.exe -xf \"" + tempZip + L"\" -C \"" + targetDir + L"\"";
        bool ok = RunHiddenProcess(tarCmd);
        if (!ok)
        {
            std::wstring psCmd = L"powershell.exe -NoProfile -Command \"Expand-Archive -Force -LiteralPath '" + tempZip + L"' -DestinationPath '" + targetDir + L"'\"";
            ok = RunHiddenProcess(psCmd);
        }

        ::DeleteFileW(tempZip.c_str());
        return ok;
    }

    bool PerformInstall(bool updateUi)
    {
        auto SetStep = [&](int pct, const wchar_t* msg)
        {
            if (updateUi && g_Setup.hProgressBar && g_Setup.hLblProgress)
            {
                ::SendMessageW(g_Setup.hProgressBar, PBM_SETPOS, static_cast<WPARAM>(pct), 0);
                ::SetWindowTextW(g_Setup.hLblProgress, msg);
                ::UpdateWindow(g_Setup.hWnd);
            }
        };

        SetStep(15, L"正在停止旧版运行实例并解压程序文件...");
        TerminateRunningFromDir(g_Setup.installDir);
        if (!ExtractEmbeddedPayload(g_Setup.installDir))
        {
            return false;
        }

        // Copy NanaZipSetup.exe itself into InstallDir for built-in uninstaller
        wchar_t selfPath[MAX_PATH] = {};
        ::GetModuleFileNameW(nullptr, selfPath, MAX_PATH);
        std::wstring destSetup = g_Setup.installDir + L"\\NanaZipSetup.exe";
        if (0 != ::_wcsicmp(selfPath, destSetup.c_str()))
        {
            ::CopyFileW(selfPath, destSetup.c_str(), FALSE);
        }

        std::wstring exePath = g_Setup.installDir + L"\\NanaZip.exe";
        std::wstring guiCliPath = g_Setup.installDir + L"\\NanaZip.Universal.Windows.exe";

        SetStep(50, L"正在创建快捷方式与注册应用信息...");
        if (g_Setup.createShortcuts)
        {
            wchar_t desktop[MAX_PATH] = {};
            if (SUCCEEDED(::SHGetFolderPathW(nullptr, CSIDL_DESKTOPDIRECTORY, nullptr, 0, desktop)))
            {
                CreateShortcutFile(
                    std::wstring(desktop) + L"\\NanaZip Fluent.lnk",
                    exePath, L"", g_Setup.installDir,
                    L"NanaZip Fluent 现代化压缩管理器", exePath);
            }
            wchar_t startMenu[MAX_PATH] = {};
            if (SUCCEEDED(::SHGetFolderPathW(nullptr, CSIDL_COMMON_PROGRAMS, nullptr, 0, startMenu)))
            {
                std::wstring smDir = std::wstring(startMenu) + L"\\NanaZip Fluent";
                ::SHCreateDirectoryExW(nullptr, smDir.c_str(), nullptr);
                CreateShortcutFile(
                    smDir + L"\\NanaZip Fluent.lnk",
                    exePath, L"", g_Setup.installDir,
                    L"NanaZip Fluent 现代化压缩管理器", exePath);
                CreateShortcutFile(
                    smDir + L"\\卸载 NanaZip Fluent.lnk",
                    destSetup, L"--uninstall", g_Setup.installDir,
                    L"卸载 NanaZip Fluent", destSetup);
            }
        }

        // Uninstall registry entry
        SetRegSz(HKEY_LOCAL_MACHINE, kUninstallKey, L"DisplayName", L"NanaZip Fluent (现代压缩管理器)");
        SetRegSz(HKEY_LOCAL_MACHINE, kUninstallKey, L"DisplayIcon", exePath + L",0");
        SetRegSz(HKEY_LOCAL_MACHINE, kUninstallKey, L"InstallLocation", g_Setup.installDir);
        SetRegSz(HKEY_LOCAL_MACHINE, kUninstallKey, L"Publisher", L"M2-Team / Fluent UI Mod");
        SetRegSz(HKEY_LOCAL_MACHINE, kUninstallKey, L"UninstallString", L"\"" + destSetup + L"\" --uninstall");
        SetRegDw(HKEY_LOCAL_MACHINE, kUninstallKey, L"NoModify", 1);
        SetRegDw(HKEY_LOCAL_MACHINE, kUninstallKey, L"NoRepair", 1);

        // Optional context menu
        if (g_Setup.addContextMenu)
        {
            SetRegSz(HKEY_CLASSES_ROOT, L"*\\shell\\NanaZipFluentOpen", nullptr, L"使用 NanaZip Fluent 打开");
            SetRegSz(HKEY_CLASSES_ROOT, L"*\\shell\\NanaZipFluentOpen", L"Icon", exePath + L",0");
            SetRegSz(HKEY_CLASSES_ROOT, L"*\\shell\\NanaZipFluentOpen\\command", nullptr, L"\"" + exePath + L"\" \"%1\"");

            SetRegSz(HKEY_CLASSES_ROOT, L"*\\shell\\NanaZipFluentCompress", nullptr, L"使用 NanaZip Fluent 添加到压缩包...");
            SetRegSz(HKEY_CLASSES_ROOT, L"*\\shell\\NanaZipFluentCompress", L"Icon", exePath + L",0");
            SetRegSz(HKEY_CLASSES_ROOT, L"*\\shell\\NanaZipFluentCompress\\command", nullptr, L"\"" + guiCliPath + L"\" a -ad \"%1\"");

            SetRegSz(HKEY_CLASSES_ROOT, L"Directory\\shell\\NanaZipFluentCompress", nullptr, L"使用 NanaZip Fluent 添加到压缩包...");
            SetRegSz(HKEY_CLASSES_ROOT, L"Directory\\shell\\NanaZipFluentCompress", L"Icon", exePath + L",0");
            SetRegSz(HKEY_CLASSES_ROOT, L"Directory\\shell\\NanaZipFluentCompress\\command", nullptr, L"\"" + guiCliPath + L"\" a -ad \"%1\"");
        }
        else
        {
            ::RegDeleteTreeW(HKEY_CLASSES_ROOT, L"*\\shell\\NanaZipFluentOpen");
            ::RegDeleteTreeW(HKEY_CLASSES_ROOT, L"*\\shell\\NanaZipFluentCompress");
            ::RegDeleteTreeW(HKEY_CLASSES_ROOT, L"Directory\\shell\\NanaZipFluentCompress");
        }

        SetStep(80, L"正在按 Windows 10/11 规范注册文件关联...");
        RegisterAssociations(g_Setup.installDir, g_Setup.setAsDefaultEnabled, g_Setup.formats);

        SetStep(95, L"正在检测系统默认应用状态...");
        g_Setup.assocReport = QueryAssociationStatuses(g_Setup.setAsDefaultEnabled, g_Setup.formats);

        SetStep(100, L"安装完成！");
        return true;
    }

    int PerformUninstall(bool silent)
    {
        SavedSetupState st = LoadSavedSetupState();
        std::wstring dir = st.PreviousInstallDir.empty() ? GetDefaultInstallDir() : st.PreviousInstallDir;

        if (!silent)
        {
            std::wstring msg = L"确定要卸载 NanaZip Fluent 并清理其注册的文件关联吗？\r\n\r\n"
                               L"安装目录：" + dir + L"\r\n"
                               L"（不会删除其他压缩软件的注册信息，也不会强行修改系统默认应用）";
            if (IDYES != ::MessageBoxW(nullptr, msg.c_str(), L"卸载 NanaZip Fluent", MB_YESNO | MB_ICONQUESTION))
            {
                return 0;
            }
        }

        TerminateRunningFromDir(dir);
        UnregisterAllAssociations(dir);

        // Remove context menu & uninstall key
        ::RegDeleteTreeW(HKEY_CLASSES_ROOT, L"*\\shell\\NanaZipFluentOpen");
        ::RegDeleteTreeW(HKEY_CLASSES_ROOT, L"*\\shell\\NanaZipFluentCompress");
        ::RegDeleteTreeW(HKEY_CLASSES_ROOT, L"Directory\\shell\\NanaZipFluentCompress");
        ::RegDeleteTreeW(HKEY_LOCAL_MACHINE, kUninstallKey);

        // Remove shortcuts
        wchar_t desktop[MAX_PATH] = {};
        if (SUCCEEDED(::SHGetFolderPathW(nullptr, CSIDL_DESKTOPDIRECTORY, nullptr, 0, desktop)))
        {
            ::DeleteFileW((std::wstring(desktop) + L"\\NanaZip Fluent.lnk").c_str());
        }
        wchar_t startMenu[MAX_PATH] = {};
        if (SUCCEEDED(::SHGetFolderPathW(nullptr, CSIDL_COMMON_PROGRAMS, nullptr, 0, startMenu)))
        {
            std::wstring smDir = std::wstring(startMenu) + L"\\NanaZip Fluent";
            ::DeleteFileW((smDir + L"\\NanaZip Fluent.lnk").c_str());
            ::DeleteFileW((smDir + L"\\卸载 NanaZip Fluent.lnk").c_str());
            ::RemoveDirectoryW(smDir.c_str());
        }

        // Remove install directory (schedule delayed delete if running from inside installDir)
        wchar_t selfPath[MAX_PATH] = {};
        ::GetModuleFileNameW(nullptr, selfPath, MAX_PATH);
        std::wstring selfStr = selfPath;
        std::wstring lowerSelf = selfStr;
        std::wstring lowerDir = dir;
        std::transform(lowerSelf.begin(), lowerSelf.end(), lowerSelf.begin(), ::towlower);
        std::transform(lowerDir.begin(), lowerDir.end(), lowerDir.begin(), ::towlower);

        if (lowerSelf.find(lowerDir) == 0)
        {
            std::wstring cmd = L"cmd.exe /c \"ping 127.0.0.1 -n 3 >nul && rd /s /q \\\"" + dir + L"\\\"\"";
            STARTUPINFOW si = {};
            si.cb = sizeof(si);
            si.dwFlags = STARTF_USESHOWWINDOW;
            si.wShowWindow = SW_HIDE;
            PROCESS_INFORMATION pi = {};
            ::CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
            if (pi.hThread) ::CloseHandle(pi.hThread);
            if (pi.hProcess) ::CloseHandle(pi.hProcess);
        }
        else
        {
            RunHiddenProcess(L"cmd.exe /c rd /s /q \"" + dir + L"\"");
        }

        if (!silent)
        {
            ::MessageBoxW(nullptr, L"NanaZip Fluent 已卸载完成，相关文件关联注册已清理。", L"卸载完成", MB_OK | MB_ICONINFORMATION);
        }
        return 0;
    }

    std::wstring BuildAssociationReportText()
    {
        std::wstring activeList, needConfirmList, notSelectedList;
        int activeCount = 0, needConfirmCount = 0, notSelectedCount = 0;

        for (const auto& item : g_Setup.assocReport)
        {
            if (item.Status == AssociationStatus::ActiveDefault)
            {
                if (!activeList.empty()) activeList += L"、";
                activeList += item.DisplayName;
                ++activeCount;
            }
            else if (item.Status == AssociationStatus::RegisteredNeedsConfirmation)
            {
                if (!needConfirmList.empty()) needConfirmList += L"、";
                needConfirmList += item.DisplayName;
                ++needConfirmCount;
            }
            else
            {
                if (!notSelectedList.empty()) notSelectedList += L"、";
                notSelectedList += item.DisplayName;
                ++notSelectedCount;
            }
        }

        std::wstring text;
        text += L"【安装目录】" + g_Setup.installDir + L"\r\n\r\n";

        if (activeCount > 0)
        {
            text += L"✔ 已由用户设置为默认应用（" + std::to_wstring(activeCount) + L" 项）：\r\n  " + activeList + L"\r\n\r\n";
        }
        else
        {
            text += L"✔ 已由用户设置为默认应用（0 项）\r\n\r\n";
        }

        if (needConfirmCount > 0)
        {
            text += L"ℹ 已注册支持的文件类型，需在 Windows 设置中手动确认默认应用（" + std::to_wstring(needConfirmCount) + L" 项）：\r\n  "
                 + needConfirmList + L"\r\n"
                 + L"  （说明：Windows 10/11 禁止安装程序直接篡改受保护的 UserChoice 项；请点击下方按钮在系统「默认应用」中一键确认。）\r\n\r\n";
        }

        if (notSelectedCount > 0)
        {
            text += L"○ 未勾选关联（" + std::to_wstring(notSelectedCount) + L" 项）：\r\n  " + notSelectedList + L"\r\n";
        }

        return text;
    }

    void UpdateFormatCheckboxesEnabled()
    {
        BOOL en = g_Setup.setAsDefaultEnabled ? TRUE : FALSE;
        for (HWND hChk : g_Setup.hFormatChecks)
        {
            ::EnableWindow(hChk, en);
        }
        ::EnableWindow(g_Setup.hBtnSelectAll, en);
        ::EnableWindow(g_Setup.hBtnDeselectAll, en);
    }

    void ShowWizardPage(int page)
    {
        g_Setup.currentPage = page;

        auto Show = [](HWND h, bool vis)
        {
            if (h) ::ShowWindow(h, vis ? SW_SHOW : SW_HIDE);
        };

        // Page 0
        Show(g_Setup.hLblWelcomeDesc, page == 0);
        Show(g_Setup.hLblDir, page == 0);
        Show(g_Setup.hEditDir, page == 0);
        Show(g_Setup.hBtnBrowse, page == 0);
        Show(g_Setup.hChkShortcuts, page == 0);
        Show(g_Setup.hChkContextMenu, page == 0);

        // Page 1
        Show(g_Setup.hChkMasterDefault, page == 1);
        Show(g_Setup.hBtnSelectAll, page == 1);
        Show(g_Setup.hBtnDeselectAll, page == 1);
        Show(g_Setup.hLblAssocNote, page == 1);
        for (HWND hChk : g_Setup.hFormatChecks)
        {
            Show(hChk, page == 1);
        }

        // Page 2
        Show(g_Setup.hProgressBar, page == 2);
        Show(g_Setup.hLblProgress, page == 2);

        // Page 3
        Show(g_Setup.hLblReportTitle, page == 3);
        Show(g_Setup.hEditReport, page == 3);
        Show(g_Setup.hBtnOpenSettings, page == 3);
        Show(g_Setup.hChkLaunch, page == 3);

        // Footer buttons
        if (page == 0)
        {
            ::ShowWindow(g_Setup.hBtnBack, SW_HIDE);
            ::SetWindowTextW(g_Setup.hBtnNext, L"下一步 >");
            ::EnableWindow(g_Setup.hBtnNext, TRUE);
            ::EnableWindow(g_Setup.hBtnCancel, TRUE);
            ::ShowWindow(g_Setup.hBtnCancel, SW_SHOW);
        }
        else if (page == 1)
        {
            ::ShowWindow(g_Setup.hBtnBack, SW_SHOW);
            ::EnableWindow(g_Setup.hBtnBack, TRUE);
            ::SetWindowTextW(g_Setup.hBtnNext, g_Setup.savedState.IsUpgrade ? L"开始升级" : L"开始安装");
            ::EnableWindow(g_Setup.hBtnNext, TRUE);
            ::EnableWindow(g_Setup.hBtnCancel, TRUE);
            ::ShowWindow(g_Setup.hBtnCancel, SW_SHOW);
            UpdateFormatCheckboxesEnabled();
        }
        else if (page == 2)
        {
            ::ShowWindow(g_Setup.hBtnBack, SW_HIDE);
            ::EnableWindow(g_Setup.hBtnNext, FALSE);
            ::EnableWindow(g_Setup.hBtnCancel, FALSE);
        }
        else if (page == 3)
        {
            ::ShowWindow(g_Setup.hBtnBack, SW_HIDE);
            ::SetWindowTextW(g_Setup.hBtnNext, L"完成");
            ::EnableWindow(g_Setup.hBtnNext, TRUE);
            ::ShowWindow(g_Setup.hBtnCancel, SW_HIDE);
            std::wstring rep = BuildAssociationReportText();
            ::SetWindowTextW(g_Setup.hEditReport, rep.c_str());
        }

        ::InvalidateRect(g_Setup.hWnd, nullptr, TRUE);
    }

    void BrowseForInstallDir()
    {
        IFileOpenDialog* pDlg = nullptr;
        if (SUCCEEDED(::CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pDlg))))
        {
            DWORD opts = 0;
            pDlg->GetOptions(&opts);
            pDlg->SetOptions(opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
            pDlg->SetTitle(L"选择 NanaZip Fluent 安装目录");
            if (SUCCEEDED(pDlg->Show(g_Setup.hWnd)))
            {
                IShellItem* pItem = nullptr;
                if (SUCCEEDED(pDlg->GetResult(&pItem)))
                {
                    PWSTR path = nullptr;
                    if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path)
                    {
                        g_Setup.installDir = path;
                        ::SetWindowTextW(g_Setup.hEditDir, path);
                        ::CoTaskMemFree(path);
                    }
                    pItem->Release();
                }
            }
            pDlg->Release();
        }
    }

    void CreateWizardControls(HWND hWnd)
    {
        const int pad = S(24);
        const int contentTop = S(86);
        const int contentW = S(640) - pad * 2;
        const int footerY = S(448);

        // Footer buttons
        g_Setup.hBtnBack = ::CreateWindowExW(0, WC_BUTTONW, L"< 上一步", WS_CHILD | BS_PUSHBUTTON,
            S(310), footerY, S(96), S(32), hWnd, reinterpret_cast<HMENU>(IDC_BTN_BACK), g_Setup.hInst, nullptr);
        g_Setup.hBtnNext = ::CreateWindowExW(0, WC_BUTTONW, L"下一步 >", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
            S(416), footerY, S(96), S(32), hWnd, reinterpret_cast<HMENU>(IDC_BTN_NEXT), g_Setup.hInst, nullptr);
        g_Setup.hBtnCancel = ::CreateWindowExW(0, WC_BUTTONW, L"取消", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            S(520), footerY, S(96), S(32), hWnd, reinterpret_cast<HMENU>(IDC_BTN_CANCEL), g_Setup.hInst, nullptr);
        ApplyControlTheme(g_Setup.hBtnBack);
        ApplyControlTheme(g_Setup.hBtnNext);
        ApplyControlTheme(g_Setup.hBtnCancel);

        // === Page 0: Welcome ===
        std::wstring welcomeText = g_Setup.savedState.IsUpgrade
            ? L"检测到本机已安装 NanaZip Fluent，本次将执行升级安装并保留您之前的文件关联选择。\r\n本程序安装至独立目录，不会覆盖原版 NanaZip。"
            : L"欢迎安装 NanaZip Fluent 现代压缩管理器（2345好压经典高效布局 + Windows 11 Fluent 视觉风格）。\r\n本程序安装至独立目录，不会覆盖系统已安装的原版 NanaZip。";
        g_Setup.hLblWelcomeDesc = ::CreateWindowExW(0, WC_STATICW, welcomeText.c_str(), WS_CHILD,
            pad, contentTop, contentW, S(48), hWnd, nullptr, g_Setup.hInst, nullptr);
        ApplyControlTheme(g_Setup.hLblWelcomeDesc);

        g_Setup.hLblDir = ::CreateWindowExW(0, WC_STATICW, L"安装目录：", WS_CHILD,
            pad, contentTop + S(62), contentW, S(20), hWnd, nullptr, g_Setup.hInst, nullptr);
        ApplyControlTheme(g_Setup.hLblDir);

        g_Setup.hEditDir = ::CreateWindowExW(WS_EX_CLIENTEDGE, WC_EDITW, g_Setup.installDir.c_str(),
            WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL,
            pad, contentTop + S(86), contentW - S(96), S(28), hWnd, reinterpret_cast<HMENU>(IDC_EDIT_DIR), g_Setup.hInst, nullptr);
        ApplyControlTheme(g_Setup.hEditDir, true);

        g_Setup.hBtnBrowse = ::CreateWindowExW(0, WC_BUTTONW, L"浏览...", WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
            pad + contentW - S(88), contentTop + S(85), S(88), S(30), hWnd, reinterpret_cast<HMENU>(IDC_BTN_BROWSE), g_Setup.hInst, nullptr);
        ApplyControlTheme(g_Setup.hBtnBrowse);

        g_Setup.hChkShortcuts = ::CreateWindowExW(0, WC_BUTTONW, L"创建桌面与开始菜单快捷方式",
            WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX,
            pad, contentTop + S(136), contentW, S(24), hWnd, reinterpret_cast<HMENU>(IDC_CHK_SHORTCUTS), g_Setup.hInst, nullptr);
        ApplyControlTheme(g_Setup.hChkShortcuts);
        ::SendMessageW(g_Setup.hChkShortcuts, BM_SETCHECK, BST_CHECKED, 0);

        g_Setup.hChkContextMenu = ::CreateWindowExW(0, WC_BUTTONW, L"添加到资源管理器右键菜单（使用 NanaZip Fluent 打开 / 压缩）",
            WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX,
            pad, contentTop + S(168), contentW, S(24), hWnd, reinterpret_cast<HMENU>(IDC_CHK_CONTEXTMENU), g_Setup.hInst, nullptr);
        ApplyControlTheme(g_Setup.hChkContextMenu);
        ::SendMessageW(g_Setup.hChkContextMenu, BM_SETCHECK, BST_CHECKED, 0);

        // === Page 1: File Associations ===
        g_Setup.hChkMasterDefault = ::CreateWindowExW(0, WC_BUTTONW, L"将 NanaZip 设置为默认压缩文件打开程序",
            WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX,
            pad, contentTop, S(340), S(26), hWnd, reinterpret_cast<HMENU>(IDC_CHK_MASTER_DEFAULT), g_Setup.hInst, nullptr);
        ApplyControlTheme(g_Setup.hChkMasterDefault);
        ::SendMessageW(g_Setup.hChkMasterDefault, WM_SETFONT, reinterpret_cast<WPARAM>(g_Setup.hBoldFont), TRUE);
        ::SendMessageW(g_Setup.hChkMasterDefault, BM_SETCHECK, g_Setup.setAsDefaultEnabled ? BST_CHECKED : BST_UNCHECKED, 0);

        g_Setup.hBtnSelectAll = ::CreateWindowExW(0, WC_BUTTONW, L"全选支持的格式", WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
            pad + contentW - S(220), contentTop - S(2), S(124), S(28), hWnd, reinterpret_cast<HMENU>(IDC_BTN_SELECT_ALL), g_Setup.hInst, nullptr);
        ApplyControlTheme(g_Setup.hBtnSelectAll);

        g_Setup.hBtnDeselectAll = ::CreateWindowExW(0, WC_BUTTONW, L"取消全选", WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
            pad + contentW - S(88), contentTop - S(2), S(88), S(28), hWnd, reinterpret_cast<HMENU>(IDC_BTN_DESELECT_ALL), g_Setup.hInst, nullptr);
        ApplyControlTheme(g_Setup.hBtnDeselectAll);

        // 3 columns x 5 rows format checkboxes
        const int gridTop = contentTop + S(42);
        const int colW = contentW / 3;
        const int rowH = S(34);
        int idx = 0;
        for (size_t i = 0; i < g_Setup.formats.size(); ++i)
        {
            if (!g_Setup.formats[i].Supported) continue;
            int col = idx % 3;
            int row = idx / 3;
            std::wstring label = std::wstring(g_Setup.formats[i].DisplayName) + L" (" + g_Setup.formats[i].Extension + L")";
            HWND hChk = ::CreateWindowExW(0, WC_BUTTONW, label.c_str(),
                WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX,
                pad + S(8) + col * colW,
                gridTop + row * rowH,
                colW - S(16),
                S(24),
                hWnd,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_CHK_FORMAT_BASE + i)),
                g_Setup.hInst,
                nullptr);
            ApplyControlTheme(hChk);
            ::SendMessageW(hChk, BM_SETCHECK, g_Setup.formats[i].Selected ? BST_CHECKED : BST_UNCHECKED, 0);
            g_Setup.hFormatChecks.push_back(hChk);
            ++idx;
        }

        g_Setup.hLblAssocNote = ::CreateWindowExW(0, WC_STATICW,
            L"说明：仅列出当前 NanaZip 核心实际支持的格式。遵循 Windows 10/11 默认应用安全机制，不修改受保护的 UserChoice 注册表；安装完成后可一键前往系统设置确认默认应用。",
            WS_CHILD,
            pad, gridTop + S(182), contentW, S(44), hWnd, nullptr, g_Setup.hInst, nullptr);
        ApplyControlTheme(g_Setup.hLblAssocNote);

        // === Page 2: Installing ===
        g_Setup.hLblProgress = ::CreateWindowExW(0, WC_STATICW, L"准备安装...", WS_CHILD,
            pad, contentTop + S(40), contentW, S(24), hWnd, reinterpret_cast<HMENU>(IDC_STATIC_PROGRESS), g_Setup.hInst, nullptr);
        ApplyControlTheme(g_Setup.hLblProgress);

        g_Setup.hProgressBar = ::CreateWindowExW(0, PROGRESS_CLASSW, nullptr, WS_CHILD | PBS_SMOOTH,
            pad, contentTop + S(74), contentW, S(22), hWnd, reinterpret_cast<HMENU>(IDC_PROGRESS_BAR), g_Setup.hInst, nullptr);
        ::SendMessageW(g_Setup.hProgressBar, PBM_SETRANGE, 0, MAKELPARAM(0, 100));

        // === Page 3: Finish & Association Status ===
        g_Setup.hLblReportTitle = ::CreateWindowExW(0, WC_STATICW, L"文件关联设置状态：", WS_CHILD,
            pad, contentTop, contentW, S(22), hWnd, nullptr, g_Setup.hInst, nullptr);
        ApplyControlTheme(g_Setup.hLblReportTitle);
        ::SendMessageW(g_Setup.hLblReportTitle, WM_SETFONT, reinterpret_cast<WPARAM>(g_Setup.hBoldFont), TRUE);

        g_Setup.hEditReport = ::CreateWindowExW(WS_EX_CLIENTEDGE, WC_EDITW, L"",
            WS_CHILD | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
            pad, contentTop + S(28), contentW, S(185), hWnd, reinterpret_cast<HMENU>(IDC_EDIT_REPORT), g_Setup.hInst, nullptr);
        ApplyControlTheme(g_Setup.hEditReport, true);

        g_Setup.hBtnOpenSettings = ::CreateWindowExW(0, WC_BUTTONW, L"打开 Windows 默认应用设置",
            WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
            pad, contentTop + S(224), S(230), S(32), hWnd, reinterpret_cast<HMENU>(IDC_BTN_OPEN_SETTINGS), g_Setup.hInst, nullptr);
        ApplyControlTheme(g_Setup.hBtnOpenSettings);

        g_Setup.hChkLaunch = ::CreateWindowExW(0, WC_BUTTONW, L"完成后立即启动 NanaZip Fluent",
            WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX,
            pad, contentTop + S(270), contentW, S(24), hWnd, reinterpret_cast<HMENU>(IDC_CHK_LAUNCH), g_Setup.hInst, nullptr);
        ApplyControlTheme(g_Setup.hChkLaunch);
        ::SendMessageW(g_Setup.hChkLaunch, BM_SETCHECK, BST_CHECKED, 0);
    }

    LRESULT CALLBACK SetupWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        switch (msg)
        {
        case WM_CREATE:
        {
            g_Setup.hWnd = hWnd;
            UINT dpi = ::GetDpiForWindow(hWnd);
            g_Setup.dpi = (dpi >= 72 && dpi <= 480) ? dpi : 96;
            InitThemeAndFonts();

            BOOL dark = g_Setup.theme.IsDark ? TRUE : FALSE;
            ::DwmSetWindowAttribute(hWnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));
            ::DwmSetWindowAttribute(hWnd, DWMWA_CAPTION_COLOR, &g_Setup.theme.Bg, sizeof(g_Setup.theme.Bg));
            ::DwmSetWindowAttribute(hWnd, DWMWA_TEXT_COLOR, &g_Setup.theme.TextPrimary, sizeof(g_Setup.theme.TextPrimary));
            DWORD corner = 2;
            ::DwmSetWindowAttribute(hWnd, DWMWA_WINDOW_CORNER_PREFERENCE, &corner, sizeof(corner));

            CreateWizardControls(hWnd);
            ShowWizardPage(g_Setup.currentPage);
            return 0;
        }
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN:
        {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            HWND hCtrl = reinterpret_cast<HWND>(lParam);
            ::SetTextColor(hdc, (hCtrl == g_Setup.hLblAssocNote) ? g_Setup.theme.TextSecondary : g_Setup.theme.TextPrimary);
            ::SetBkMode(hdc, TRANSPARENT);
            return reinterpret_cast<LRESULT>(g_Setup.theme.hBgBrush);
        }
        case WM_CTLCOLOREDIT:
        {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            ::SetTextColor(hdc, g_Setup.theme.TextPrimary);
            ::SetBkColor(hdc, g_Setup.theme.CardBg);
            return reinterpret_cast<LRESULT>(g_Setup.theme.hCardBrush);
        }
        case WM_PAINT:
        {
            PAINTSTRUCT ps = {};
            HDC hdc = ::BeginPaint(hWnd, &ps);
            RECT rc = {};
            ::GetClientRect(hWnd, &rc);

            // Main background
            ::FillRect(hdc, &rc, g_Setup.theme.hBgBrush);

            // Footer strip
            RECT rcFooter = { 0, S(432), rc.right, rc.bottom };
            ::FillRect(hdc, &rcFooter, g_Setup.theme.hFooterBrush);
            HBRUSH hBorder = ::CreateSolidBrush(g_Setup.theme.Border);
            RECT rcLine = { 0, S(432), rc.right, S(433) };
            ::FillRect(hdc, &rcLine, hBorder);

            // Header divider
            RECT rcHeadLine = { S(24), S(74), rc.right - S(24), S(75) };
            ::FillRect(hdc, &rcHeadLine, hBorder);
            ::DeleteObject(hBorder);

            // Header Title & Subtitle
            const wchar_t* title = L"";
            const wchar_t* subtitle = L"";
            switch (g_Setup.currentPage)
            {
            case 0:
                title = g_Setup.savedState.IsUpgrade ? L"升级 NanaZip Fluent" : L"安装 NanaZip Fluent";
                subtitle = L"步骤 1 / 3 — 选择安装目录与快捷方式选项";
                break;
            case 1:
                title = L"设置压缩文件关联";
                subtitle = L"步骤 2 / 3 — 选择希望使用 NanaZip 打开的压缩文件格式。";
                break;
            case 2:
                title = L"正在安装 NanaZip Fluent";
                subtitle = L"正在复制文件并注册 Windows 10/11 规范文件关联...";
                break;
            case 3:
                title = L"安装完成 — 文件关联设置";
                subtitle = L"步骤 3 / 3 — 查看文件关联状态，可按需在 Windows 设置中确认默认应用";
                break;
            }

            ::SetBkMode(hdc, TRANSPARENT);
            HFONT oldF = static_cast<HFONT>(::SelectObject(hdc, g_Setup.hTitleFont));
            ::SetTextColor(hdc, g_Setup.theme.TextPrimary);
            RECT rcT = { S(24), S(16), rc.right - S(24), S(44) };
            ::DrawTextW(hdc, title, -1, &rcT, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

            ::SelectObject(hdc, g_Setup.hSubFont);
            ::SetTextColor(hdc, g_Setup.theme.TextSecondary);
            RECT rcS = { S(24), S(46), rc.right - S(24), S(68) };
            ::DrawTextW(hdc, subtitle, -1, &rcS, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

            ::SelectObject(hdc, oldF);
            ::EndPaint(hWnd, &ps);
            return 0;
        }
        case WM_NOTIFY:
        {
            LPNMHDR hdr = reinterpret_cast<LPNMHDR>(lParam);
            if (hdr && hdr->code == NM_CUSTOMDRAW && g_Setup.theme.IsDark)
            {
                wchar_t cls[32] = {};
                ::GetClassNameW(hdr->hwndFrom, cls, ARRAYSIZE(cls));
                if (0 == ::_wcsicmp(cls, WC_BUTTONW))
                {
                    LONG_PTR style = ::GetWindowLongPtrW(hdr->hwndFrom, GWL_STYLE);
                    if ((style & BS_TYPEMASK) == BS_AUTOCHECKBOX || (style & BS_TYPEMASK) == BS_CHECKBOX)
                    {
                        LPNMCUSTOMDRAW cd = reinterpret_cast<LPNMCUSTOMDRAW>(lParam);
                        if (cd->dwDrawStage == CDDS_PREPAINT)
                        {
                            // Draw the checkbox box via theme, then draw crisp bright text
                            RECT rc = cd->rc;
                            ::FillRect(cd->hdc, &rc, g_Setup.theme.hBgBrush);

                            const int boxSize = S(16);
                            RECT rcBox = {
                                rc.left,
                                rc.top + ((rc.bottom - rc.top) - boxSize) / 2,
                                rc.left + boxSize,
                                rc.top + ((rc.bottom - rc.top) + boxSize) / 2
                            };

                            BOOL checked = (BST_CHECKED == ::SendMessageW(hdr->hwndFrom, BM_GETCHECK, 0, 0));
                            BOOL enabled = ::IsWindowEnabled(hdr->hwndFrom);
                            HTHEME hTheme = ::OpenThemeData(hdr->hwndFrom, L"DarkMode_Explorer::Button");
                            if (!hTheme) hTheme = ::OpenThemeData(hdr->hwndFrom, L"Button");
                            if (hTheme)
                            {
                                int state = checked
                                    ? (enabled ? CBS_CHECKEDNORMAL : CBS_CHECKEDDISABLED)
                                    : (enabled ? CBS_UNCHECKEDNORMAL : CBS_UNCHECKEDDISABLED);
                                ::DrawThemeBackground(hTheme, cd->hdc, BP_CHECKBOX, state, &rcBox, nullptr);
                                ::CloseThemeData(hTheme);
                            }

                            wchar_t text[256] = {};
                            ::GetWindowTextW(hdr->hwndFrom, text, ARRAYSIZE(text));
                            RECT rcText = rc;
                            rcText.left = rcBox.right + S(8);
                            ::SetBkMode(cd->hdc, TRANSPARENT);
                            ::SetTextColor(cd->hdc, enabled ? g_Setup.theme.TextPrimary : g_Setup.theme.TextSecondary);
                            HFONT hFont = reinterpret_cast<HFONT>(::SendMessageW(hdr->hwndFrom, WM_GETFONT, 0, 0));
                            HFONT oldFont = hFont ? static_cast<HFONT>(::SelectObject(cd->hdc, hFont)) : nullptr;
                            ::DrawTextW(cd->hdc, text, -1, &rcText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                            if (oldFont) ::SelectObject(cd->hdc, oldFont);

                            return CDRF_SKIPDEFAULT;
                        }
                    }
                }
            }
            break;
        }
        case WM_COMMAND:
        {
            const int id = LOWORD(wParam);
            if (id == IDC_BTN_BROWSE)
            {
                BrowseForInstallDir();
                return 0;
            }
            if (id == IDC_CHK_MASTER_DEFAULT)
            {
                g_Setup.setAsDefaultEnabled = (BST_CHECKED == ::SendMessageW(g_Setup.hChkMasterDefault, BM_GETCHECK, 0, 0));
                UpdateFormatCheckboxesEnabled();
                return 0;
            }
            if (id == IDC_BTN_SELECT_ALL)
            {
                for (size_t i = 0; i < g_Setup.hFormatChecks.size(); ++i)
                {
                    ::SendMessageW(g_Setup.hFormatChecks[i], BM_SETCHECK, BST_CHECKED, 0);
                    g_Setup.formats[i].Selected = true;
                }
                return 0;
            }
            if (id == IDC_BTN_DESELECT_ALL)
            {
                for (size_t i = 0; i < g_Setup.hFormatChecks.size(); ++i)
                {
                    ::SendMessageW(g_Setup.hFormatChecks[i], BM_SETCHECK, BST_UNCHECKED, 0);
                    g_Setup.formats[i].Selected = false;
                }
                return 0;
            }
            if (id >= IDC_CHK_FORMAT_BASE && id < IDC_CHK_FORMAT_BASE + static_cast<int>(g_Setup.formats.size()))
            {
                size_t idx = static_cast<size_t>(id - IDC_CHK_FORMAT_BASE);
                g_Setup.formats[idx].Selected = (BST_CHECKED == ::SendMessageW(g_Setup.hFormatChecks[idx], BM_GETCHECK, 0, 0));
                return 0;
            }
            if (id == IDC_BTN_OPEN_SETTINGS)
            {
                OpenWindowsDefaultAppsSettings();
                return 0;
            }
            if (id == IDC_BTN_BACK)
            {
                if (g_Setup.currentPage == 1)
                {
                    ShowWizardPage(0);
                }
                return 0;
            }
            if (id == IDC_BTN_NEXT)
            {
                if (g_Setup.currentPage == 0)
                {
                    wchar_t dirBuf[MAX_PATH] = {};
                    ::GetWindowTextW(g_Setup.hEditDir, dirBuf, MAX_PATH);
                    if (dirBuf[0] == L'\0')
                    {
                        ::MessageBoxW(hWnd, L"请选择有效的安装目录。", L"提示", MB_OK | MB_ICONWARNING);
                        return 0;
                    }
                    g_Setup.installDir = dirBuf;
                    g_Setup.createShortcuts = (BST_CHECKED == ::SendMessageW(g_Setup.hChkShortcuts, BM_GETCHECK, 0, 0));
                    g_Setup.addContextMenu = (BST_CHECKED == ::SendMessageW(g_Setup.hChkContextMenu, BM_GETCHECK, 0, 0));
                    ShowWizardPage(1);
                }
                else if (g_Setup.currentPage == 1)
                {
                    ShowWizardPage(2);
                    if (!PerformInstall(true))
                    {
                        ::MessageBoxW(hWnd, L"安装过程中解压文件失败，请确认拥有管理员权限且目标路径可写。", L"安装失败", MB_OK | MB_ICONERROR);
                        ShowWizardPage(0);
                        return 0;
                    }
                    ShowWizardPage(3);
                }
                else if (g_Setup.currentPage == 3)
                {
                    g_Setup.launchAfterFinish = (BST_CHECKED == ::SendMessageW(g_Setup.hChkLaunch, BM_GETCHECK, 0, 0));
                    if (g_Setup.launchAfterFinish)
                    {
                        std::wstring exe = g_Setup.installDir + L"\\NanaZip.exe";
                        ::ShellExecuteW(nullptr, L"open", exe.c_str(), nullptr, g_Setup.installDir.c_str(), SW_SHOWNORMAL);
                    }
                    ::DestroyWindow(hWnd);
                }
                return 0;
            }
            if (id == IDC_BTN_CANCEL)
            {
                ::DestroyWindow(hWnd);
                return 0;
            }
            break;
        }
        case WM_DESTROY:
            ::PostQuitMessage(0);
            return 0;
        }
        return ::DefWindowProcW(hWnd, msg, wParam, lParam);
    }

    void ApplySavedSelections()
    {
        g_Setup.formats = GetDefaultSupportedFormats();
        g_Setup.savedState = LoadSavedSetupState();
        g_Setup.installDir = g_Setup.savedState.PreviousInstallDir.empty()
            ? GetDefaultInstallDir()
            : g_Setup.savedState.PreviousInstallDir;
        g_Setup.setAsDefaultEnabled = g_Setup.savedState.SetAsDefaultEnabled;

        if (g_Setup.savedState.IsUpgrade)
        {
            // Preserve previous user format selection on upgrade
            for (auto& fmt : g_Setup.formats)
            {
                std::wstring extLower = fmt.Extension;
                std::transform(extLower.begin(), extLower.end(), extLower.begin(), ::towlower);
                bool found = std::find(
                    g_Setup.savedState.PreviousSelectedExtensions.begin(),
                    g_Setup.savedState.PreviousSelectedExtensions.end(),
                    extLower) != g_Setup.savedState.PreviousSelectedExtensions.end();
                fmt.Selected = found;
            }
        }
    }
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow)
{
    ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    INITCOMMONCONTROLSEX icex = { sizeof(icex), ICC_STANDARD_CLASSES | ICC_PROGRESS_CLASS };
    ::InitCommonControlsEx(&icex);

    g_Setup.hInst = hInstance;
    ApplySavedSelections();

    int argc = 0;
    LPWSTR* argv = ::CommandLineToArgvW(::GetCommandLineW(), &argc);
    bool uninstallMode = false;
    bool silentMode = false;
    bool installSilent = false;
    bool hasFormatsOverride = false;
    std::wstring formatsOverride;

    for (int i = 1; i < argc; ++i)
    {
        std::wstring arg = argv[i];
        if (arg == L"--uninstall") uninstallMode = true;
        else if (arg == L"--silent") silentMode = true;
        else if (arg == L"--install-silent") { installSilent = true; silentMode = true; }
        else if (arg == L"--no-default") g_Setup.setAsDefaultEnabled = false;
        else if (arg.rfind(L"--dir=", 0) == 0) g_Setup.installDir = arg.substr(6);
        else if (arg.rfind(L"--formats=", 0) == 0) { hasFormatsOverride = true; formatsOverride = arg.substr(10); }
        else if (arg.rfind(L"--screenshot-page=", 0) == 0) g_Setup.currentPage = ::_wtoi(arg.substr(18).c_str());
    }
    if (argv) ::LocalFree(argv);

    if (uninstallMode)
    {
        int rc = PerformUninstall(silentMode);
        ::CoUninitialize();
        return rc;
    }

    if (hasFormatsOverride)
    {
        for (auto& fmt : g_Setup.formats) fmt.Selected = false;
        size_t start = 0;
        while (start < formatsOverride.size())
        {
            size_t pos = formatsOverride.find(L';', start);
            std::wstring tok = (pos == std::wstring::npos) ? formatsOverride.substr(start) : formatsOverride.substr(start, pos - start);
            if (!tok.empty())
            {
                if (tok[0] != L'.') tok.insert(tok.begin(), L'.');
                for (auto& fmt : g_Setup.formats)
                {
                    if (0 == ::_wcsicmp(fmt.Extension, tok.c_str())) fmt.Selected = true;
                }
            }
            if (pos == std::wstring::npos) break;
            start = pos + 1;
        }
    }

    if (installSilent)
    {
        bool ok = PerformInstall(false);
        ::CoUninitialize();
        return ok ? 0 : 1;
    }

    // If opening directly on Finish page for screenshot preview, query real statuses
    if (g_Setup.currentPage == 3)
    {
        g_Setup.assocReport = QueryAssociationStatuses(g_Setup.setAsDefaultEnabled, g_Setup.formats);
    }

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = SetupWndProc;
    wc.hInstance = hInstance;
    wc.hIcon = ::LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_SETUP_ICON));
    wc.hCursor = ::LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kSetupWindowClass;
    ::RegisterClassExW(&wc);

    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rc = { 0, 0, 640, 496 };
    ::AdjustWindowRect(&rc, style, FALSE);
    const int winW = rc.right - rc.left;
    const int winH = rc.bottom - rc.top;
    const int screenW = ::GetSystemMetrics(SM_CXSCREEN);
    const int screenH = ::GetSystemMetrics(SM_CYSCREEN);

    HWND hWnd = ::CreateWindowExW(
        0,
        kSetupWindowClass,
        L"NanaZip Fluent 安装向导",
        style,
        (screenW - winW) / 2,
        (screenH - winH) / 2,
        winW,
        winH,
        nullptr,
        nullptr,
        hInstance,
        nullptr);

    if (!hWnd)
    {
        ::CoUninitialize();
        return 1;
    }

    ::ShowWindow(hWnd, nCmdShow);
    ::UpdateWindow(hWnd);

    MSG msg = {};
    while (::GetMessageW(&msg, nullptr, 0, 0) > 0)
    {
        if (!::IsDialogMessageW(hWnd, &msg))
        {
            ::TranslateMessage(&msg);
            ::DispatchMessageW(&msg);
        }
    }

    ::CoUninitialize();
    return 0;
}
