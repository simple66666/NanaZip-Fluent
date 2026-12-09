/*
 * PROJECT:    NanaZip Fluent Setup
 * FILE:       FileAssociations.h
 * PURPOSE:    Windows 10/11 Compliant Archive File Association Manager
 *             Strictly adheres to Windows Default Apps security model:
 *             NEVER modifies protected UserChoice registry keys.
 */

#ifndef NANAZIP_SETUP_FILE_ASSOCIATIONS_H
#define NANAZIP_SETUP_FILE_ASSOCIATIONS_H

#include <Windows.h>
#include <string>
#include <vector>

namespace NanaZipSetup
{
    struct ArchiveFormatInfo
    {
        const wchar_t* Extension;      // e.g. L".zip"
        const wchar_t* DisplayName;    // e.g. L"ZIP"
        const wchar_t* ProgId;         // e.g. L"NanaZipFluent.zip"
        const wchar_t* FriendlyType;   // e.g. L"NanaZip ZIP 压缩文件"
        bool Supported;                // Verified against NanaZip core
        bool Selected;                 // User checkbox state
    };

    enum class AssociationStatus
    {
        NotSelected = 0,
        RegisteredNeedsConfirmation,
        ActiveDefault
    };

    struct FormatStatusResult
    {
        std::wstring Extension;
        std::wstring DisplayName;
        std::wstring ProgId;
        std::wstring CurrentSystemProgId;
        AssociationStatus Status;
    };

    struct SavedSetupState
    {
        bool IsUpgrade;
        std::wstring PreviousInstallDir;
        bool SetAsDefaultEnabled;
        std::vector<std::wstring> PreviousSelectedExtensions;
    };

    constexpr const wchar_t* kAppRegName = L"NanaZipFluent";
    constexpr const wchar_t* kAppCapabilitiesKey = L"SOFTWARE\\NanaZip_Fluent\\Capabilities";
    constexpr const wchar_t* kSetupStateKey = L"SOFTWARE\\NanaZip_Fluent\\Setup";
    constexpr const wchar_t* kRegisteredAppsKey = L"SOFTWARE\\RegisteredApplications";
    constexpr const wchar_t* kUninstallKey = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\NanaZip_Fluent";

    std::vector<ArchiveFormatInfo> GetDefaultSupportedFormats();
    SavedSetupState LoadSavedSetupState();
    void SaveSetupState(
        const std::wstring& installDir,
        bool setAsDefaultEnabled,
        const std::vector<ArchiveFormatInfo>& formats);

    bool RegisterAssociations(
        const std::wstring& installDir,
        bool setAsDefaultEnabled,
        const std::vector<ArchiveFormatInfo>& formats);

    void UnregisterAllAssociations(const std::wstring& installDir);

    std::vector<FormatStatusResult> QueryAssociationStatuses(
        bool setAsDefaultEnabled,
        const std::vector<ArchiveFormatInfo>& formats);

    void OpenWindowsDefaultAppsSettings();
}

#endif // NANAZIP_SETUP_FILE_ASSOCIATIONS_H
