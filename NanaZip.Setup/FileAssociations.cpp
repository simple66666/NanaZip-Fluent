/*
 * PROJECT:    NanaZip Fluent Setup
 * FILE:       FileAssociations.cpp
 * PURPOSE:    Windows 10/11 Compliant Archive File Association Manager
 */

#include "FileAssociations.h"

#include <ShlObj.h>
#include <ShObjIdl_core.h>
#include <shellapi.h>
#include <algorithm>
#include <cwctype>

#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "advapi32.lib")

namespace NanaZipSetup
{
    namespace
    {
        std::wstring ToLower(std::wstring s)
        {
            std::transform(s.begin(), s.end(), s.begin(), [](wchar_t ch)
            {
                return static_cast<wchar_t>(::towlower(ch));
            });
            return s;
        }

        bool SetRegString(HKEY root, const wchar_t* subKey, const wchar_t* valueName, const std::wstring& value)
        {
            HKEY hKey = nullptr;
            if (ERROR_SUCCESS != ::RegCreateKeyExW(
                root,
                subKey,
                0,
                nullptr,
                REG_OPTION_NON_VOLATILE,
                KEY_SET_VALUE,
                nullptr,
                &hKey,
                nullptr))
            {
                return false;
            }
            const DWORD bytes = static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t));
            LONG rc = ::RegSetValueExW(
                hKey,
                valueName,
                0,
                REG_SZ,
                reinterpret_cast<const BYTE*>(value.c_str()),
                bytes);
            ::RegCloseKey(hKey);
            return ERROR_SUCCESS == rc;
        }

        bool SetRegDword(HKEY root, const wchar_t* subKey, const wchar_t* valueName, DWORD value)
        {
            HKEY hKey = nullptr;
            if (ERROR_SUCCESS != ::RegCreateKeyExW(
                root,
                subKey,
                0,
                nullptr,
                REG_OPTION_NON_VOLATILE,
                KEY_SET_VALUE,
                nullptr,
                &hKey,
                nullptr))
            {
                return false;
            }
            LONG rc = ::RegSetValueExW(
                hKey,
                valueName,
                0,
                REG_DWORD,
                reinterpret_cast<const BYTE*>(&value),
                sizeof(value));
            ::RegCloseKey(hKey);
            return ERROR_SUCCESS == rc;
        }

        bool SetRegEmptyValue(HKEY root, const wchar_t* subKey, const wchar_t* valueName)
        {
            HKEY hKey = nullptr;
            if (ERROR_SUCCESS != ::RegCreateKeyExW(
                root,
                subKey,
                0,
                nullptr,
                REG_OPTION_NON_VOLATILE,
                KEY_SET_VALUE,
                nullptr,
                &hKey,
                nullptr))
            {
                return false;
            }
            LONG rc = ::RegSetValueExW(hKey, valueName, 0, REG_NONE, nullptr, 0);
            ::RegCloseKey(hKey);
            return ERROR_SUCCESS == rc;
        }

        void DeleteRegValueSafe(HKEY root, const wchar_t* subKey, const wchar_t* valueName)
        {
            HKEY hKey = nullptr;
            if (ERROR_SUCCESS == ::RegOpenKeyExW(root, subKey, 0, KEY_SET_VALUE, &hKey))
            {
                ::RegDeleteValueW(hKey, valueName);
                ::RegCloseKey(hKey);
            }
        }

        bool ReadRegString(HKEY root, const wchar_t* subKey, const wchar_t* valueName, std::wstring& out)
        {
            DWORD type = 0;
            DWORD bytes = 0;
            if (ERROR_SUCCESS != ::RegGetValueW(
                root,
                subKey,
                valueName,
                RRF_RT_REG_SZ,
                &type,
                nullptr,
                &bytes) || bytes < sizeof(wchar_t))
            {
                return false;
            }
            std::wstring buf(bytes / sizeof(wchar_t), L'\0');
            if (ERROR_SUCCESS != ::RegGetValueW(
                root,
                subKey,
                valueName,
                RRF_RT_REG_SZ,
                &type,
                &buf[0],
                &bytes))
            {
                return false;
            }
            while (!buf.empty() && buf.back() == L'\0')
            {
                buf.pop_back();
            }
            out = std::move(buf);
            return true;
        }

        bool ReadRegDword(HKEY root, const wchar_t* subKey, const wchar_t* valueName, DWORD& out)
        {
            DWORD size = sizeof(DWORD);
            return ERROR_SUCCESS == ::RegGetValueW(
                root,
                subKey,
                valueName,
                RRF_RT_REG_DWORD,
                nullptr,
                &out,
                &size);
        }

        void UnregisterSingleFormat(const ArchiveFormatInfo& fmt)
        {
            // Remove ONLY NanaZipFluent's own ProgID
            std::wstring progIdKey = L"SOFTWARE\\Classes\\";
            progIdKey += fmt.ProgId;
            ::RegDeleteTreeW(HKEY_LOCAL_MACHINE, progIdKey.c_str());

            // Remove ONLY NanaZipFluent's own value from OpenWithProgids (never touch other apps or UserChoice!)
            std::wstring openWithKey = L"SOFTWARE\\Classes\\";
            openWithKey += fmt.Extension;
            openWithKey += L"\\OpenWithProgids";
            DeleteRegValueSafe(HKEY_LOCAL_MACHINE, openWithKey.c_str(), fmt.ProgId);

            // Remove from Capabilities\FileAssociations
            std::wstring capAssocKey = std::wstring(kAppCapabilitiesKey) + L"\\FileAssociations";
            DeleteRegValueSafe(HKEY_LOCAL_MACHINE, capAssocKey.c_str(), fmt.Extension);

            // Remove from Applications\NanaZip.exe\SupportedTypes
            DeleteRegValueSafe(
                HKEY_LOCAL_MACHINE,
                L"SOFTWARE\\Classes\\Applications\\NanaZip.exe\\SupportedTypes",
                fmt.Extension);
        }
    }

    std::vector<ArchiveFormatInfo> GetDefaultSupportedFormats()
    {
        // All 14 formats verified supported via NanaZip.Universal.Console.exe i
        return {
            { L".zip",  L"ZIP",  L"NanaZipFluent.zip",  L"NanaZip ZIP 压缩文件",  true, true },
            { L".7z",   L"7Z",   L"NanaZipFluent.7z",   L"NanaZip 7Z 压缩文件",   true, true },
            { L".rar",  L"RAR",  L"NanaZipFluent.rar",  L"NanaZip RAR 压缩文件",  true, true },
            { L".tar",  L"TAR",  L"NanaZipFluent.tar",  L"NanaZip TAR 归档文件",  true, true },
            { L".gz",   L"GZ",   L"NanaZipFluent.gz",   L"NanaZip GZ 压缩文件",   true, true },
            { L".bz2",  L"BZ2",  L"NanaZipFluent.bz2",  L"NanaZip BZ2 压缩文件",  true, true },
            { L".xz",   L"XZ",   L"NanaZipFluent.xz",   L"NanaZip XZ 压缩文件",   true, true },
            { L".iso",  L"ISO",  L"NanaZipFluent.iso",  L"NanaZip ISO 镜像文件",  true, true },
            { L".cab",  L"CAB",  L"NanaZipFluent.cab",  L"NanaZip CAB 压缩包",    true, true },
            { L".wim",  L"WIM",  L"NanaZipFluent.wim",  L"NanaZip WIM 映像文件",  true, true },
            { L".arj",  L"ARJ",  L"NanaZipFluent.arj",  L"NanaZip ARJ 压缩文件",  true, true },
            { L".lzh",  L"LZH",  L"NanaZipFluent.lzh",  L"NanaZip LZH 压缩文件",  true, true },
            { L".lzma", L"LZMA", L"NanaZipFluent.lzma", L"NanaZip LZMA 压缩文件", true, true },
            { L".zst",  L"ZST",  L"NanaZipFluent.zst",  L"NanaZip ZST 压缩文件",  true, true }
        };
    }

    SavedSetupState LoadSavedSetupState()
    {
        SavedSetupState state = {};
        state.IsUpgrade = false;
        state.SetAsDefaultEnabled = true;

        std::wstring prevDir;
        if (ReadRegString(HKEY_LOCAL_MACHINE, kSetupStateKey, L"InstallDir", prevDir) && !prevDir.empty())
        {
            state.IsUpgrade = true;
            state.PreviousInstallDir = prevDir;
        }
        else if (ReadRegString(HKEY_LOCAL_MACHINE, kUninstallKey, L"InstallLocation", prevDir) && !prevDir.empty())
        {
            state.IsUpgrade = true;
            state.PreviousInstallDir = prevDir;
        }

        DWORD defaultEnabled = 1;
        if (ReadRegDword(HKEY_LOCAL_MACHINE, kSetupStateKey, L"SetAsDefaultEnabled", defaultEnabled))
        {
            state.SetAsDefaultEnabled = (defaultEnabled != 0);
        }

        std::wstring savedFormats;
        if (ReadRegString(HKEY_LOCAL_MACHINE, kSetupStateKey, L"SelectedFormats", savedFormats))
        {
            size_t start = 0;
            while (start < savedFormats.size())
            {
                size_t pos = savedFormats.find(L';', start);
                std::wstring token = (pos == std::wstring::npos)
                    ? savedFormats.substr(start)
                    : savedFormats.substr(start, pos - start);
                if (!token.empty())
                {
                    if (token[0] != L'.')
                    {
                        token.insert(token.begin(), L'.');
                    }
                    state.PreviousSelectedExtensions.push_back(ToLower(token));
                }
                if (pos == std::wstring::npos)
                {
                    break;
                }
                start = pos + 1;
            }
        }

        return state;
    }

    void SaveSetupState(
        const std::wstring& installDir,
        bool setAsDefaultEnabled,
        const std::vector<ArchiveFormatInfo>& formats)
    {
        SetRegString(HKEY_LOCAL_MACHINE, kSetupStateKey, L"InstallDir", installDir);
        SetRegDword(HKEY_LOCAL_MACHINE, kSetupStateKey, L"SetAsDefaultEnabled", setAsDefaultEnabled ? 1 : 0);

        std::wstring joined;
        for (const auto& fmt : formats)
        {
            if (fmt.Supported && fmt.Selected)
            {
                if (!joined.empty())
                {
                    joined += L';';
                }
                joined += fmt.Extension;
            }
        }
        SetRegString(HKEY_LOCAL_MACHINE, kSetupStateKey, L"SelectedFormats", joined);
    }

    bool RegisterAssociations(
        const std::wstring& installDir,
        bool setAsDefaultEnabled,
        const std::vector<ArchiveFormatInfo>& formats)
    {
        std::wstring exePath = installDir;
        if (!exePath.empty() && exePath.back() != L'\\')
        {
            exePath += L'\\';
        }
        exePath += L"NanaZip.exe";

        std::wstring openCmd = L"\"" + exePath + L"\" \"%1\"";
        std::wstring iconPath = L"\"" + exePath + L"\",0";

        // 1. Register Application (Applications\NanaZip.exe)
        SetRegString(
            HKEY_LOCAL_MACHINE,
            L"SOFTWARE\\Classes\\Applications\\NanaZip.exe",
            L"FriendlyAppName",
            L"NanaZip Fluent");
        SetRegString(
            HKEY_LOCAL_MACHINE,
            L"SOFTWARE\\Classes\\Applications\\NanaZip.exe\\DefaultIcon",
            nullptr,
            iconPath);
        SetRegString(
            HKEY_LOCAL_MACHINE,
            L"SOFTWARE\\Classes\\Applications\\NanaZip.exe\\shell\\open\\command",
            nullptr,
            openCmd);

        // 2. Register Capabilities & RegisteredApplications (Windows 10/11 Default Apps model)
        SetRegString(HKEY_LOCAL_MACHINE, kAppCapabilitiesKey, L"ApplicationName", L"NanaZip Fluent");
        SetRegString(
            HKEY_LOCAL_MACHINE,
            kAppCapabilitiesKey,
            L"ApplicationDescription",
            L"NanaZip Fluent 现代化压缩文件管理器（2345好压布局 + Windows 11 Fluent 风格）");

        int registeredCount = 0;
        for (const auto& fmt : formats)
        {
            if (!fmt.Supported)
            {
                continue;
            }

            if (setAsDefaultEnabled && fmt.Selected)
            {
                // 2a. Register ProgID: HKLM\SOFTWARE\Classes\NanaZipFluent.<ext>
                std::wstring progIdKey = std::wstring(L"SOFTWARE\\Classes\\") + fmt.ProgId;
                SetRegString(HKEY_LOCAL_MACHINE, progIdKey.c_str(), nullptr, fmt.FriendlyType);
                SetRegString(HKEY_LOCAL_MACHINE, (progIdKey + L"\\DefaultIcon").c_str(), nullptr, iconPath);
                SetRegString(HKEY_LOCAL_MACHINE, (progIdKey + L"\\shell\\open\\command").c_str(), nullptr, openCmd);

                // 2b. Additively register in OpenWithProgids (NEVER touches UserChoice or other apps!)
                std::wstring openWithKey = std::wstring(L"SOFTWARE\\Classes\\") + fmt.Extension + L"\\OpenWithProgids";
                SetRegEmptyValue(HKEY_LOCAL_MACHINE, openWithKey.c_str(), fmt.ProgId);

                // 2c. Register in Capabilities\FileAssociations for Windows Settings -> Default Apps
                std::wstring capAssocKey = std::wstring(kAppCapabilitiesKey) + L"\\FileAssociations";
                SetRegString(HKEY_LOCAL_MACHINE, capAssocKey.c_str(), fmt.Extension, fmt.ProgId);

                // 2d. Register in Applications\NanaZip.exe\SupportedTypes
                SetRegEmptyValue(
                    HKEY_LOCAL_MACHINE,
                    L"SOFTWARE\\Classes\\Applications\\NanaZip.exe\\SupportedTypes",
                    fmt.Extension);

                ++registeredCount;
            }
            else
            {
                // User unchecked this format (or disabled master toggle): clean up ONLY our own ProgID/registration
                UnregisterSingleFormat(fmt);
            }
        }

        if (registeredCount > 0)
        {
            SetRegString(HKEY_LOCAL_MACHINE, kRegisteredAppsKey, kAppRegName, kAppCapabilitiesKey);
        }
        else
        {
            DeleteRegValueSafe(HKEY_LOCAL_MACHINE, kRegisteredAppsKey, kAppRegName);
        }

        // Persist user choice for future upgrades
        SaveSetupState(installDir, setAsDefaultEnabled, formats);

        // Notify Windows Shell to refresh file associations & Open With entries
        ::SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
        return true;
    }

    void UnregisterAllAssociations(const std::wstring& installDir)
    {
        auto formats = GetDefaultSupportedFormats();
        for (const auto& fmt : formats)
        {
            UnregisterSingleFormat(fmt);
        }

        // Remove RegisteredApplications entry
        DeleteRegValueSafe(HKEY_LOCAL_MACHINE, kRegisteredAppsKey, kAppRegName);

        // Remove NanaZip_Fluent Capabilities & Setup state
        ::RegDeleteTreeW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\NanaZip_Fluent");

        // Remove Applications\NanaZip.exe ONLY if it points to our installDir
        std::wstring cmd;
        if (ReadRegString(
            HKEY_LOCAL_MACHINE,
            L"SOFTWARE\\Classes\\Applications\\NanaZip.exe\\shell\\open\\command",
            nullptr,
            cmd))
        {
            std::wstring lowerCmd = ToLower(cmd);
            std::wstring lowerDir = ToLower(installDir);
            if (!lowerDir.empty() && lowerCmd.find(lowerDir) != std::wstring::npos)
            {
                ::RegDeleteTreeW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Classes\\Applications\\NanaZip.exe");
            }
        }

        // Notify Shell
        ::SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    }

    std::vector<FormatStatusResult> QueryAssociationStatuses(
        bool setAsDefaultEnabled,
        const std::vector<ArchiveFormatInfo>& formats)
    {
        std::vector<FormatStatusResult> results;

        IApplicationAssociationRegistration* pAAR = nullptr;
        HRESULT hrCo = ::CoCreateInstance(
            CLSID_ApplicationAssociationRegistration,
            nullptr,
            CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(&pAAR));

        for (const auto& fmt : formats)
        {
            if (!fmt.Supported)
            {
                continue;
            }

            FormatStatusResult r = {};
            r.Extension = fmt.Extension;
            r.DisplayName = fmt.DisplayName;
            r.ProgId = fmt.ProgId;

            if (!setAsDefaultEnabled || !fmt.Selected)
            {
                r.Status = AssociationStatus::NotSelected;
                results.push_back(std::move(r));
                continue;
            }

            bool isDefault = false;
            if (SUCCEEDED(hrCo) && pAAR)
            {
                LPWSTR currentProgId = nullptr;
                if (SUCCEEDED(pAAR->QueryCurrentDefault(
                    fmt.Extension,
                    AT_FILEEXTENSION,
                    AL_EFFECTIVE,
                    &currentProgId)) && currentProgId)
                {
                    r.CurrentSystemProgId = currentProgId;
                    if (0 == ::_wcsicmp(currentProgId, fmt.ProgId))
                    {
                        isDefault = true;
                    }
                    ::CoTaskMemFree(currentProgId);
                }
            }

            r.Status = isDefault
                ? AssociationStatus::ActiveDefault
                : AssociationStatus::RegisteredNeedsConfirmation;

            results.push_back(std::move(r));
        }

        if (pAAR)
        {
            pAAR->Release();
        }

        return results;
    }

    void OpenWindowsDefaultAppsSettings()
    {
        // Windows 11 22H2+ supports deep-linking directly to the registered application's Default Apps page
        std::wstring deepLink = std::wstring(L"ms-settings:defaultapps?registeredAppMachine=") + kAppRegName;
        HINSTANCE hRes = ::ShellExecuteW(nullptr, L"open", deepLink.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        if (reinterpret_cast<INT_PTR>(hRes) <= 32)
        {
            ::ShellExecuteW(nullptr, L"open", L"ms-settings:defaultapps", nullptr, nullptr, SW_SHOWNORMAL);
        }
    }
}
