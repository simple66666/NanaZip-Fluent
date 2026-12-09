/*
 * PROJECT:    NanaZip (Fluent UI Modernization)
 * FILE:       FluentDialogHelper.h
 * PURPOSE:    Shared Windows 11 Fluent Design dialog modernization helper
 */

#ifndef NANAZIP_FLUENT_DIALOG_HELPER_H
#define NANAZIP_FLUENT_DIALOG_HELPER_H

#include <Windows.h>
#include <CommCtrl.h>
#include <dwmapi.h>
#include <uxtheme.h>

#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "uxtheme.lib")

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

namespace NanaZipFluentDialog
{
    inline bool IsDarkMode()
    {
        DWORD value = 1;
        DWORD size = sizeof(value);
        if (ERROR_SUCCESS == ::RegGetValueW(
            HKEY_CURRENT_USER,
            L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
            L"AppsUseLightTheme",
            RRF_RT_REG_DWORD,
            nullptr,
            &value,
            &size))
        {
            return value == 0;
        }
        return false;
    }

    inline HFONT GetDialogFont(UINT dpi)
    {
        static HFONT s_font = nullptr;
        static UINT s_fontDpi = 0;
        if (!s_font || s_fontDpi != dpi)
        {
            if (s_font)
            {
                ::DeleteObject(s_font);
            }
            LOGFONTW lf = {};
            lf.lfHeight = -::MulDiv(9, static_cast<int>(dpi), 72);
            lf.lfWeight = FW_NORMAL;
            lf.lfQuality = CLEARTYPE_QUALITY;
            lf.lfCharSet = DEFAULT_CHARSET;
            ::wcsncpy_s(lf.lfFaceName, L"Microsoft YaHei UI", _TRUNCATE);
            s_font = ::CreateFontIndirectW(&lf);
            s_fontDpi = dpi;
        }
        return s_font;
    }

    inline void ApplyModernTheme(HWND hDlg)
    {
        if (!hDlg || !::IsWindow(hDlg))
        {
            return;
        }

        const bool isDark = IsDarkMode();
        BOOL darkAttr = isDark ? TRUE : FALSE;
        ::DwmSetWindowAttribute(
            hDlg,
            DWMWA_USE_IMMERSIVE_DARK_MODE,
            &darkAttr,
            sizeof(darkAttr));

        COLORREF captionColor = isDark ? RGB(0x20, 0x20, 0x20) : RGB(0xF3, 0xF3, 0xF3);
        ::DwmSetWindowAttribute(
            hDlg,
            DWMWA_CAPTION_COLOR,
            &captionColor,
            sizeof(captionColor));

        COLORREF textColor = isDark ? RGB(0xF5, 0xF5, 0xF5) : RGB(0x1A, 0x1A, 0x1A);
        ::DwmSetWindowAttribute(
            hDlg,
            DWMWA_TEXT_COLOR,
            &textColor,
            sizeof(textColor));

        DWORD cornerPref = 2; // DWMWCP_ROUND
        ::DwmSetWindowAttribute(
            hDlg,
            DWMWA_WINDOW_CORNER_PREFERENCE,
            &cornerPref,
            sizeof(cornerPref));

        UINT dpi = 96;
        if (HDC hdc = ::GetDC(hDlg))
        {
            int cap = ::GetDeviceCaps(hdc, LOGPIXELSY);
            if (cap >= 72 && cap <= 480)
            {
                dpi = static_cast<UINT>(cap);
            }
            ::ReleaseDC(hDlg, hdc);
        }

        struct ChildContext
        {
            HFONT font;
            bool isDark;
        } ctx = { GetDialogFont(dpi), isDark };

        ::EnumChildWindows(
            hDlg,
            [](HWND child, LPARAM lParam) -> BOOL
            {
                auto* p = reinterpret_cast<ChildContext*>(lParam);
                wchar_t cls[64] = {};
                ::GetClassNameW(child, cls, ARRAYSIZE(cls));

                ::SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(p->font), TRUE);

                if (0 == ::_wcsicmp(cls, WC_BUTTONW) ||
                    0 == ::_wcsicmp(cls, WC_LISTVIEWW) ||
                    0 == ::_wcsicmp(cls, WC_TREEVIEWW))
                {
                    ::SetWindowTheme(
                        child,
                        p->isDark ? L"DarkMode_Explorer" : L"Explorer",
                        nullptr);
                }
                else if (0 == ::_wcsicmp(cls, WC_COMBOBOXW) ||
                         0 == ::_wcsicmp(cls, WC_COMBOBOXEXW))
                {
                    ::SetWindowTheme(
                        child,
                        p->isDark ? L"DarkMode_CFD" : L"CFD",
                        nullptr);
                }
                else if (0 == ::_wcsicmp(cls, WC_EDITW))
                {
                    ::SetWindowTheme(
                        child,
                        p->isDark ? L"DarkMode_CFD" : L"CFD",
                        nullptr);
                }
                return TRUE;
            },
            reinterpret_cast<LPARAM>(&ctx));
    }

    inline void SetEditPlaceholder(HWND hDlg, int controlId, const wchar_t* placeholder)
    {
        HWND hEdit = ::GetDlgItem(hDlg, controlId);
        if (hEdit && placeholder)
        {
            ::SendMessageW(hEdit, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(placeholder));
        }
    }
}

#endif // NANAZIP_FLUENT_DIALOG_HELPER_H
