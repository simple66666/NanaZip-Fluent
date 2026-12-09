/*
 * PROJECT:    NanaZip (Fluent UI Modernization)
 * FILE:       FluentTheme.cpp
 * PURPOSE:    Unified Windows 11 Fluent Design + 2345 Classic Layout UI Module
 */

#include "FluentTheme.h"

#include <windowsx.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <vssym32.h>
#include <gdiplus.h>
#include <algorithm>

#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "gdiplus.lib")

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

namespace NanaZipFluent
{
    namespace
    {
        ULONG_PTR g_GdiplusToken = 0;
        bool g_GdiplusInitialized = false;

        constexpr const wchar_t* kToolBarClass = L"NanaZip::FluentToolBar";
        constexpr const wchar_t* kAddressBarClass = L"NanaZip::FluentAddressBar";
        constexpr const wchar_t* kStatusBarClass = L"NanaZip::FluentStatusBar";
        constexpr UINT_PTR kCopyFeedbackTimerId = 4001;

        Gdiplus::Color ToGdipColor(COLORREF cr, BYTE alpha = 255)
        {
            return Gdiplus::Color(alpha, GetRValue(cr), GetGValue(cr), GetBValue(cr));
        }

        void AddRoundedRectPath(
            Gdiplus::GraphicsPath& path,
            float x,
            float y,
            float w,
            float h,
            float radius)
        {
            const float d = radius * 2.0f;
            if (d <= 0.5f || w <= d || h <= d)
            {
                path.AddRectangle(Gdiplus::RectF(x, y, w, h));
                return;
            }
            path.AddArc(x, y, d, d, 180.0f, 90.0f);
            path.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
            path.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
            path.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
            path.CloseFigure();
        }

        void FillRoundedRect(
            HDC hdc,
            const RECT& rc,
            float radius,
            COLORREF fillColor,
            BYTE alpha = 255)
        {
            Gdiplus::Graphics g(hdc);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            Gdiplus::GraphicsPath path;
            AddRoundedRectPath(
                path,
                static_cast<float>(rc.left),
                static_cast<float>(rc.top),
                static_cast<float>(rc.right - rc.left),
                static_cast<float>(rc.bottom - rc.top),
                radius);
            Gdiplus::SolidBrush brush(ToGdipColor(fillColor, alpha));
            g.FillPath(&brush, &path);
        }

        void DrawRoundedRect(
            HDC hdc,
            const RECT& rc,
            float radius,
            COLORREF borderColor,
            float penWidth = 1.0f)
        {
            Gdiplus::Graphics g(hdc);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            Gdiplus::GraphicsPath path;
            const float inset = penWidth * 0.5f;
            AddRoundedRectPath(
                path,
                static_cast<float>(rc.left) + inset,
                static_cast<float>(rc.top) + inset,
                static_cast<float>(rc.right - rc.left) - penWidth,
                static_cast<float>(rc.bottom - rc.top) - penWidth,
                radius);
            Gdiplus::Pen pen(ToGdipColor(borderColor), penWidth);
            g.DrawPath(&pen, &path);
        }

        void FillSolidRect(HDC hdc, const RECT& rc, COLORREF color)
        {
            HBRUSH hBrush = ::CreateSolidBrush(color);
            ::FillRect(hdc, &rc, hBrush);
            ::DeleteObject(hBrush);
        }

        void DrawHorizontalLine(HDC hdc, int x1, int x2, int y, COLORREF color)
        {
            RECT rc = { x1, y, x2, y + 1 };
            FillSolidRect(hdc, rc, color);
        }

        void DrawVerticalLine(HDC hdc, int x, int y1, int y2, COLORREF color)
        {
            RECT rc = { x, y1, x + 1, y2 };
            FillSolidRect(hdc, rc, color);
        }

        bool HasFontInstalled(const wchar_t* faceName)
        {
            struct EnumCtx
            {
                bool found;
            } ctx = { false };

            HDC hdc = ::GetDC(nullptr);
            if (!hdc)
            {
                return false;
            }

            LOGFONTW lf = {};
            lf.lfCharSet = DEFAULT_CHARSET;
            ::wcsncpy_s(lf.lfFaceName, faceName, _TRUNCATE);

            ::EnumFontFamiliesExW(
                hdc,
                &lf,
                [](const LOGFONTW*, const TEXTMETRICW*, DWORD, LPARAM lParam) -> int
                {
                    auto* p = reinterpret_cast<EnumCtx*>(lParam);
                    p->found = true;
                    return 0;
                },
                reinterpret_cast<LPARAM>(&ctx),
                0);

            ::ReleaseDC(nullptr, hdc);
            return ctx.found;
        }

        const wchar_t* GetBestIconFontName()
        {
            static const wchar_t* s_iconFont = []() -> const wchar_t*
            {
                if (HasFontInstalled(L"Segoe Fluent Icons"))
                {
                    return L"Segoe Fluent Icons";
                }
                return L"Segoe MDL2 Assets";
            }();
            return s_iconFont;
        }

        const wchar_t* GetBestUIFontName()
        {
            static const wchar_t* s_uiFont = []() -> const wchar_t*
            {
                if (HasFontInstalled(L"Microsoft YaHei UI"))
                {
                    return L"Microsoft YaHei UI";
                }
                if (HasFontInstalled(L"Segoe UI Variable Text"))
                {
                    return L"Segoe UI Variable Text";
                }
                return L"Segoe UI";
            }();
            return s_uiFont;
        }
    }

    void Initialize()
    {
        if (!g_GdiplusInitialized)
        {
            Gdiplus::GdiplusStartupInput input;
            if (Gdiplus::Ok == Gdiplus::GdiplusStartup(&g_GdiplusToken, &input, nullptr))
            {
                g_GdiplusInitialized = true;
            }
        }
    }

    void Uninitialize()
    {
        if (g_GdiplusInitialized)
        {
            Gdiplus::GdiplusShutdown(g_GdiplusToken);
            g_GdiplusToken = 0;
            g_GdiplusInitialized = false;
        }
    }

    bool IsSystemDarkMode()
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

    FluentColors GetColors()
    {
        FluentColors c = {};
        c.IsDark = IsSystemDarkMode();

        if (!c.IsDark)
        {
            // Windows 11 Fluent Light Palette
            c.Accent        = RGB(0x00, 0x67, 0xC0);
            c.AccentHover   = RGB(0x00, 0x5A, 0x9E);
            c.AccentPressed = RGB(0x00, 0x45, 0x78);
            c.AccentSubtle  = RGB(0xE8, 0xF3, 0xFC);

            c.ChromeBg      = RGB(0xF3, 0xF3, 0xF3);
            c.SurfaceBg     = RGB(0xFF, 0xFF, 0xFF);
            c.SecondaryBg   = RGB(0xF9, 0xF9, 0xF9);

            c.HoverBg       = RGB(0xE8, 0xE8, 0xE8);
            c.PressedBg     = RGB(0xDC, 0xDC, 0xDC);

            c.BorderSubtle  = RGB(0xE5, 0xE5, 0xE5);
            c.BorderControl = RGB(0xD1, 0xD1, 0xD1);
            c.BorderFocus   = RGB(0x00, 0x67, 0xC0);

            c.TextPrimary   = RGB(0x1A, 0x1A, 0x1A);
            c.TextSecondary = RGB(0x5C, 0x5C, 0x5C);
            c.TextDisabled  = RGB(0xA0, 0xA0, 0xA0);

            c.Success       = RGB(0x10, 0x7C, 0x10);
            c.Warning       = RGB(0xCA, 0x50, 0x10);
            c.Danger        = RGB(0xC4, 0x2B, 0x1C);
        }
        else
        {
            // Windows 11 Fluent Dark Palette
            c.Accent        = RGB(0x60, 0xCD, 0xFF);
            c.AccentHover   = RGB(0x4C, 0xC2, 0xFF);
            c.AccentPressed = RGB(0x38, 0xB4, 0xF5);
            c.AccentSubtle  = RGB(0x1E, 0x35, 0x48);

            c.ChromeBg      = RGB(0x20, 0x20, 0x20);
            c.SurfaceBg     = RGB(0x19, 0x19, 0x19);
            c.SecondaryBg   = RGB(0x26, 0x26, 0x26);

            c.HoverBg       = RGB(0x2D, 0x2D, 0x2D);
            c.PressedBg     = RGB(0x36, 0x36, 0x36);

            c.BorderSubtle  = RGB(0x35, 0x35, 0x35);
            c.BorderControl = RGB(0x48, 0x48, 0x48);
            c.BorderFocus   = RGB(0x60, 0xCD, 0xFF);

            c.TextPrimary   = RGB(0xF5, 0xF5, 0xF5);
            c.TextSecondary = RGB(0xB8, 0xB8, 0xB8);
            c.TextDisabled  = RGB(0x6E, 0x6E, 0x6E);

            c.Success       = RGB(0x6C, 0xCB, 0x5F);
            c.Warning       = RGB(0xFC, 0xE1, 0x00);
            c.Danger        = RGB(0xFF, 0x99, 0xA4);
        }

        return c;
    }

    int ScaleDpi(int value, UINT dpi)
    {
        return ::MulDiv(value, static_cast<int>(dpi), USER_DEFAULT_SCREEN_DPI);
    }

    UINT GetWindowDpiSafe(HWND hWnd)
    {
        if (hWnd && ::IsWindow(hWnd))
        {
            UINT dpi = ::GetDpiForWindow(hWnd);
            if (dpi >= 72 && dpi <= 480)
            {
                return dpi;
            }
        }
        return USER_DEFAULT_SCREEN_DPI;
    }

    HFONT CreateUIFont(UINT dpi, int pointSize, bool bold)
    {
        LOGFONTW lf = {};
        lf.lfHeight = -::MulDiv(pointSize, static_cast<int>(dpi), 72);
        lf.lfWeight = bold ? FW_SEMIBOLD : FW_NORMAL;
        lf.lfQuality = CLEARTYPE_QUALITY;
        lf.lfCharSet = DEFAULT_CHARSET;
        ::wcsncpy_s(lf.lfFaceName, GetBestUIFontName(), _TRUNCATE);
        return ::CreateFontIndirectW(&lf);
    }

    HFONT CreateIconFont(UINT dpi, int pixelSize)
    {
        LOGFONTW lf = {};
        lf.lfHeight = -ScaleDpi(pixelSize, dpi);
        lf.lfWeight = FW_NORMAL;
        lf.lfQuality = CLEARTYPE_QUALITY;
        lf.lfCharSet = DEFAULT_CHARSET;
        ::wcsncpy_s(lf.lfFaceName, GetBestIconFontName(), _TRUNCATE);
        return ::CreateFontIndirectW(&lf);
    }

    void ApplyFluentWindowChrome(HWND hWnd)
    {
        if (!hWnd || !::IsWindow(hWnd))
        {
            return;
        }

        FluentColors colors = GetColors();
        BOOL darkMode = colors.IsDark ? TRUE : FALSE;
        ::DwmSetWindowAttribute(
            hWnd,
            DWMWA_USE_IMMERSIVE_DARK_MODE,
            &darkMode,
            sizeof(darkMode));

        COLORREF captionColor = colors.ChromeBg;
        ::DwmSetWindowAttribute(
            hWnd,
            DWMWA_CAPTION_COLOR,
            &captionColor,
            sizeof(captionColor));

        COLORREF textColor = colors.TextPrimary;
        ::DwmSetWindowAttribute(
            hWnd,
            DWMWA_TEXT_COLOR,
            &textColor,
            sizeof(textColor));

        DWORD cornerPref = 2; // DWMWCP_ROUND
        ::DwmSetWindowAttribute(
            hWnd,
            DWMWA_WINDOW_CORNER_PREFERENCE,
            &cornerPref,
            sizeof(cornerPref));
    }

    void ApplyFluentListViewStyle(HWND hListView)
    {
        if (!hListView || !::IsWindow(hListView))
        {
            return;
        }

        FluentColors colors = GetColors();

        // Remove dated 3D sunken client edge
        LONG_PTR exStyle = ::GetWindowLongPtrW(hListView, GWL_EXSTYLE);
        if (exStyle & WS_EX_CLIENTEDGE)
        {
            ::SetWindowLongPtrW(hListView, GWL_EXSTYLE, exStyle & ~WS_EX_CLIENTEDGE);
            ::SetWindowPos(
                hListView,
                nullptr,
                0, 0, 0, 0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
        }

        // Apply Windows 11 Explorer theme for rounded hover & selection highlights
        ::SetWindowTheme(
            hListView,
            colors.IsDark ? L"DarkMode_Explorer" : L"Explorer",
            nullptr);

        ListView_SetBkColor(hListView, colors.SurfaceBg);
        ListView_SetTextBkColor(hListView, colors.SurfaceBg);
        ListView_SetTextColor(hListView, colors.TextPrimary);

        UINT dpi = GetWindowDpiSafe(hListView);
        static HFONT s_listFont = nullptr;
        static UINT s_listFontDpi = 0;
        if (!s_listFont || s_listFontDpi != dpi)
        {
            if (s_listFont)
            {
                ::DeleteObject(s_listFont);
            }
            s_listFont = CreateUIFont(dpi, 9, false);
            s_listFontDpi = dpi;
        }
        ::SendMessageW(hListView, WM_SETFONT, reinterpret_cast<WPARAM>(s_listFont), TRUE);

        HWND hHeader = ListView_GetHeader(hListView);
        if (hHeader)
        {
            ::SetWindowTheme(
                hHeader,
                colors.IsDark ? L"DarkMode_ItemsView" : L"ItemsView",
                nullptr);
            ::SendMessageW(hHeader, WM_SETFONT, reinterpret_cast<WPARAM>(s_listFont), TRUE);
        }
    }

    void ApplyFluentDialogTheme(HWND hDlg)
    {
        if (!hDlg || !::IsWindow(hDlg))
        {
            return;
        }

        ApplyFluentWindowChrome(hDlg);
        FluentColors colors = GetColors();
        UINT dpi = GetWindowDpiSafe(hDlg);

        static HFONT s_dlgFont = nullptr;
        static UINT s_dlgFontDpi = 0;
        if (!s_dlgFont || s_dlgFontDpi != dpi)
        {
            if (s_dlgFont)
            {
                ::DeleteObject(s_dlgFont);
            }
            s_dlgFont = CreateUIFont(dpi, 9, false);
            s_dlgFontDpi = dpi;
        }

        struct ChildCtx
        {
            HFONT font;
            bool isDark;
        } ctx = { s_dlgFont, colors.IsDark };

        ::EnumChildWindows(
            hDlg,
            [](HWND child, LPARAM lParam) -> BOOL
            {
                auto* p = reinterpret_cast<ChildCtx*>(lParam);
                wchar_t cls[64] = {};
                ::GetClassNameW(child, cls, ARRAYSIZE(cls));

                ::SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(p->font), TRUE);

                if (0 == ::_wcsicmp(cls, WC_LISTVIEWW))
                {
                    ApplyFluentListViewStyle(child);
                }
                else if (0 == ::_wcsicmp(cls, WC_TREEVIEWW))
                {
                    ::SetWindowTheme(
                        child,
                        p->isDark ? L"DarkMode_Explorer" : L"Explorer",
                        nullptr);
                }
                else if (0 == ::_wcsicmp(cls, WC_BUTTONW))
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
                return TRUE;
            },
            reinterpret_cast<LPARAM>(&ctx));
    }

    // =========================================================================
    // CFluentToolBar
    // =========================================================================

    CFluentToolBar::CFluentToolBar() :
        m_hWnd(nullptr),
        m_hParent(nullptr),
        m_hTooltip(nullptr),
        m_hInst(nullptr),
        m_hLabelFont(nullptr),
        m_hIconFont(nullptr),
        m_dpi(USER_DEFAULT_SCREEN_DPI),
        m_hotIndex(-1),
        m_pressedIndex(-1),
        m_trackingMouse(false)
    {
    }

    CFluentToolBar::~CFluentToolBar()
    {
        Destroy();
    }

    bool CFluentToolBar::Create(HWND parentWnd, HINSTANCE hInst)
    {
        Initialize();
        m_hParent = parentWnd;
        m_hInst = hInst;

        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = CFluentToolBar::WndProc;
        wc.hInstance = hInst;
        wc.hCursor = ::LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = kToolBarClass;
        ::RegisterClassExW(&wc);

        m_hWnd = ::CreateWindowExW(
            0,
            kToolBarClass,
            L"",
            WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
            0, 0, 100, 66,
            parentWnd,
            nullptr,
            hInst,
            this);

        if (!m_hWnd)
        {
            return false;
        }

        m_dpi = GetWindowDpiSafe(m_hWnd);
        UpdateFonts();

        m_hTooltip = ::CreateWindowExW(
            WS_EX_TOPMOST,
            TOOLTIPS_CLASSW,
            nullptr,
            WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP,
            CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
            m_hWnd,
            nullptr,
            hInst,
            nullptr);

        return true;
    }

    void CFluentToolBar::Destroy()
    {
        if (m_hTooltip)
        {
            ::DestroyWindow(m_hTooltip);
            m_hTooltip = nullptr;
        }
        if (m_hWnd)
        {
            ::DestroyWindow(m_hWnd);
            m_hWnd = nullptr;
        }
        if (m_hLabelFont)
        {
            ::DeleteObject(m_hLabelFont);
            m_hLabelFont = nullptr;
        }
        if (m_hIconFont)
        {
            ::DeleteObject(m_hIconFont);
            m_hIconFont = nullptr;
        }
    }

    int CFluentToolBar::GetPreferredHeight() const
    {
        return ScaleDpi(64, m_dpi);
    }

    void CFluentToolBar::ClearItems()
    {
        m_items.clear();
        m_hotIndex = -1;
        m_pressedIndex = -1;
    }

    void CFluentToolBar::AddButton(
        UINT commandId,
        wchar_t iconGlyph,
        const wchar_t* label,
        const wchar_t* tooltip,
        ToolBarAccent accent,
        bool rightAligned)
    {
        ToolBarItem item = {};
        item.CommandId = commandId;
        item.IsSeparator = false;
        item.IsRightAligned = rightAligned;
        item.Enabled = true;
        item.Accent = accent;
        item.IconGlyph = iconGlyph;
        item.Label = label ? label : L"";
        item.Tooltip = (tooltip && tooltip[0]) ? tooltip : item.Label;
        m_items.push_back(std::move(item));
    }

    void CFluentToolBar::AddSeparator()
    {
        ToolBarItem item = {};
        item.IsSeparator = true;
        item.Enabled = false;
        m_items.push_back(std::move(item));
    }

    void CFluentToolBar::SetButtonEnabled(UINT commandId, bool enabled)
    {
        for (auto& item : m_items)
        {
            if (!item.IsSeparator && item.CommandId == commandId)
            {
                if (item.Enabled != enabled)
                {
                    item.Enabled = enabled;
                    if (m_hWnd)
                    {
                        ::InvalidateRect(m_hWnd, &item.Bounds, FALSE);
                    }
                }
                break;
            }
        }
    }

    void CFluentToolBar::RefreshLayout()
    {
        if (!m_hWnd)
        {
            return;
        }
        RECT rc = {};
        ::GetClientRect(m_hWnd, &rc);
        ComputeLayout(rc.right - rc.left, rc.bottom - rc.top);
        UpdateTooltips();
        ::InvalidateRect(m_hWnd, nullptr, FALSE);
    }

    void CFluentToolBar::RefreshTheme()
    {
        if (!m_hWnd)
        {
            return;
        }
        m_dpi = GetWindowDpiSafe(m_hWnd);
        UpdateFonts();
        RefreshLayout();
    }

    void CFluentToolBar::UpdateFonts()
    {
        if (m_hLabelFont)
        {
            ::DeleteObject(m_hLabelFont);
        }
        if (m_hIconFont)
        {
            ::DeleteObject(m_hIconFont);
        }
        m_hLabelFont = CreateUIFont(m_dpi, 9, false);
        m_hIconFont = CreateIconFont(m_dpi, 20);
    }

    void CFluentToolBar::ComputeLayout(int width, int height)
    {
        const int padX = ScaleDpi(8, m_dpi);
        const int padY = ScaleDpi(5, m_dpi);
        const int btnGap = ScaleDpi(2, m_dpi);
        const int sepWidth = ScaleDpi(13, m_dpi);
        const int minBtnW = ScaleDpi(56, m_dpi);
        const int btnH = height - padY * 2 - 1;

        HDC hdc = ::GetDC(m_hWnd);
        HFONT oldFont = hdc ? static_cast<HFONT>(::SelectObject(hdc, m_hLabelFont)) : nullptr;

        int leftX = padX;
        int rightX = width - padX;

        // First pass: left-aligned items
        for (auto& item : m_items)
        {
            if (item.IsRightAligned)
            {
                continue;
            }
            if (item.IsSeparator)
            {
                item.Bounds = { leftX, padY + ScaleDpi(6, m_dpi), leftX + sepWidth, height - padY - ScaleDpi(6, m_dpi) };
                leftX += sepWidth;
            }
            else
            {
                int textW = 0;
                if (hdc && !item.Label.empty())
                {
                    SIZE sz = {};
                    ::GetTextExtentPoint32W(hdc, item.Label.c_str(), static_cast<int>(item.Label.size()), &sz);
                    textW = sz.cx + ScaleDpi(18, m_dpi);
                }
                int btnW = (std::max)(minBtnW, textW);
                item.Bounds = { leftX, padY, leftX + btnW, padY + btnH };
                leftX += btnW + btnGap;
            }
        }

        // Second pass: right-aligned items (from right to left)
        for (int i = static_cast<int>(m_items.size()) - 1; i >= 0; --i)
        {
            auto& item = m_items[static_cast<size_t>(i)];
            if (!item.IsRightAligned || item.IsSeparator)
            {
                continue;
            }
            int textW = 0;
            if (hdc && !item.Label.empty())
            {
                SIZE sz = {};
                ::GetTextExtentPoint32W(hdc, item.Label.c_str(), static_cast<int>(item.Label.size()), &sz);
                textW = sz.cx + ScaleDpi(18, m_dpi);
            }
            int btnW = (std::max)(minBtnW, textW);
            if (rightX - btnW > leftX + ScaleDpi(8, m_dpi))
            {
                item.Bounds = { rightX - btnW, padY, rightX, padY + btnH };
                rightX -= (btnW + btnGap);
            }
            else
            {
                item.Bounds = { 0, 0, 0, 0 };
            }
        }

        if (hdc)
        {
            if (oldFont)
            {
                ::SelectObject(hdc, oldFont);
            }
            ::ReleaseDC(m_hWnd, hdc);
        }
    }

    void CFluentToolBar::UpdateTooltips()
    {
        if (!m_hTooltip)
        {
            return;
        }
        int count = static_cast<int>(::SendMessageW(m_hTooltip, TTM_GETTOOLCOUNT, 0, 0));
        for (int i = count - 1; i >= 0; --i)
        {
            TOOLINFOW ti = {};
            ti.cbSize = sizeof(ti);
            ti.hwnd = m_hWnd;
            if (::SendMessageW(m_hTooltip, TTM_ENUMTOOLSW, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(&ti)))
            {
                ::SendMessageW(m_hTooltip, TTM_DELTOOLW, 0, reinterpret_cast<LPARAM>(&ti));
            }
        }

        for (size_t i = 0; i < m_items.size(); ++i)
        {
            const auto& item = m_items[i];
            if (item.IsSeparator || item.Bounds.right <= item.Bounds.left)
            {
                continue;
            }
            TOOLINFOW ti = {};
            ti.cbSize = sizeof(ti);
            ti.uFlags = TTF_SUBCLASS;
            ti.hwnd = m_hWnd;
            ti.uId = static_cast<UINT_PTR>(i + 1);
            ti.rect = item.Bounds;
            ti.lpszText = const_cast<LPWSTR>(item.Tooltip.c_str());
            ::SendMessageW(m_hTooltip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&ti));
        }
    }

    int CFluentToolBar::HitTest(int x, int y) const
    {
        POINT pt = { x, y };
        for (size_t i = 0; i < m_items.size(); ++i)
        {
            const auto& item = m_items[i];
            if (!item.IsSeparator && item.Enabled && ::PtInRect(&item.Bounds, pt))
            {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    void CFluentToolBar::OnPaint()
    {
        PAINTSTRUCT ps = {};
        HDC hdc = ::BeginPaint(m_hWnd, &ps);

        RECT rcClient = {};
        ::GetClientRect(m_hWnd, &rcClient);
        const int w = rcClient.right - rcClient.left;
        const int h = rcClient.bottom - rcClient.top;
        if (w <= 0 || h <= 0)
        {
            ::EndPaint(m_hWnd, &ps);
            return;
        }

        HDC memDC = ::CreateCompatibleDC(hdc);
        HBITMAP memBmp = ::CreateCompatibleBitmap(hdc, w, h);
        HBITMAP oldBmp = static_cast<HBITMAP>(::SelectObject(memDC, memBmp));

        const FluentColors colors = GetColors();
        FillSolidRect(memDC, rcClient, colors.ChromeBg);
        DrawHorizontalLine(memDC, 0, w, h - 1, colors.BorderSubtle);

        ::SetBkMode(memDC, TRANSPARENT);
        const float radius = static_cast<float>(ScaleDpi(6, m_dpi));

        for (size_t i = 0; i < m_items.size(); ++i)
        {
            const auto& item = m_items[i];
            if (item.Bounds.right <= item.Bounds.left)
            {
                continue;
            }

            if (item.IsSeparator)
            {
                const int cx = (item.Bounds.left + item.Bounds.right) / 2;
                DrawVerticalLine(memDC, cx, item.Bounds.top, item.Bounds.bottom, colors.BorderControl);
                continue;
            }

            const bool isHot = (static_cast<int>(i) == m_hotIndex);
            const bool isPressed = (static_cast<int>(i) == m_pressedIndex);

            if (item.Enabled)
            {
                if (isPressed)
                {
                    FillRoundedRect(memDC, item.Bounds, radius, colors.PressedBg);
                    DrawRoundedRect(memDC, item.Bounds, radius, colors.BorderControl, 1.0f);
                }
                else if (isHot)
                {
                    FillRoundedRect(memDC, item.Bounds, radius, colors.HoverBg);
                    DrawRoundedRect(memDC, item.Bounds, radius, colors.BorderSubtle, 1.0f);
                }
            }

            // Icon color
            COLORREF iconColor = colors.TextPrimary;
            if (!item.Enabled)
            {
                iconColor = colors.TextDisabled;
            }
            else if (item.Accent == ToolBarAccent::Primary)
            {
                iconColor = isPressed ? colors.AccentPressed : (isHot ? colors.AccentHover : colors.Accent);
            }
            else if (item.Accent == ToolBarAccent::Success)
            {
                iconColor = colors.Success;
            }
            else if (item.Accent == ToolBarAccent::Danger)
            {
                iconColor = (isHot || isPressed) ? colors.Danger : colors.TextPrimary;
            }
            else if (isHot)
            {
                iconColor = colors.Accent;
            }

            // Draw icon glyph
            RECT rcIcon = item.Bounds;
            rcIcon.top += ScaleDpi(5, m_dpi);
            rcIcon.bottom = rcIcon.top + ScaleDpi(26, m_dpi);
            if (isPressed)
            {
                ::OffsetRect(&rcIcon, 0, 1);
            }

            HFONT oldFont = static_cast<HFONT>(::SelectObject(memDC, m_hIconFont));
            ::SetTextColor(memDC, iconColor);
            wchar_t glyphStr[2] = { item.IconGlyph, L'\0' };
            ::DrawTextW(memDC, glyphStr, 1, &rcIcon, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            // Draw label
            RECT rcLabel = item.Bounds;
            rcLabel.top = rcIcon.bottom + ScaleDpi(1, m_dpi);
            rcLabel.bottom = item.Bounds.bottom - ScaleDpi(3, m_dpi);
            if (isPressed)
            {
                ::OffsetRect(&rcLabel, 0, 1);
            }

            ::SelectObject(memDC, m_hLabelFont);
            ::SetTextColor(memDC, item.Enabled ? colors.TextPrimary : colors.TextDisabled);
            ::DrawTextW(
                memDC,
                item.Label.c_str(),
                static_cast<int>(item.Label.size()),
                &rcLabel,
                DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

            ::SelectObject(memDC, oldFont);
        }

        ::BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
        ::SelectObject(memDC, oldBmp);
        ::DeleteObject(memBmp);
        ::DeleteDC(memDC);
        ::EndPaint(m_hWnd, &ps);
    }

    LRESULT CALLBACK CFluentToolBar::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        CFluentToolBar* self = reinterpret_cast<CFluentToolBar*>(::GetWindowLongPtrW(hWnd, GWLP_USERDATA));
        if (msg == WM_NCCREATE)
        {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            self = static_cast<CFluentToolBar*>(cs->lpCreateParams);
            self->m_hWnd = hWnd;
            ::SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            return ::DefWindowProcW(hWnd, msg, wParam, lParam);
        }
        if (self)
        {
            return self->HandleMessage(msg, wParam, lParam);
        }
        return ::DefWindowProcW(hWnd, msg, wParam, lParam);
    }

    LRESULT CFluentToolBar::HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam)
    {
        switch (msg)
        {
        case WM_ERASEBKGND:
            return 1;
        case WM_SIZE:
            ComputeLayout(LOWORD(lParam), HIWORD(lParam));
            UpdateTooltips();
            ::InvalidateRect(m_hWnd, nullptr, FALSE);
            return 0;
        case WM_PAINT:
            OnPaint();
            return 0;
        case WM_MOUSEMOVE:
        {
            if (!m_trackingMouse)
            {
                TRACKMOUSEEVENT tme = {};
                tme.cbSize = sizeof(tme);
                tme.dwFlags = TME_LEAVE;
                tme.hwndTrack = m_hWnd;
                ::TrackMouseEvent(&tme);
                m_trackingMouse = true;
            }
            int idx = HitTest(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (idx != m_hotIndex)
            {
                m_hotIndex = idx;
                ::InvalidateRect(m_hWnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_MOUSELEAVE:
            m_trackingMouse = false;
            if (m_hotIndex != -1 || m_pressedIndex != -1)
            {
                m_hotIndex = -1;
                m_pressedIndex = -1;
                ::InvalidateRect(m_hWnd, nullptr, FALSE);
            }
            return 0;
        case WM_LBUTTONDOWN:
        {
            int idx = HitTest(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (idx != -1)
            {
                m_pressedIndex = idx;
                ::SetCapture(m_hWnd);
                ::InvalidateRect(m_hWnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_LBUTTONUP:
        {
            if (::GetCapture() == m_hWnd)
            {
                ::ReleaseCapture();
            }
            int idx = HitTest(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            int clicked = m_pressedIndex;
            m_pressedIndex = -1;
            ::InvalidateRect(m_hWnd, nullptr, FALSE);
            if (clicked != -1 && clicked == idx && clicked < static_cast<int>(m_items.size()))
            {
                UINT cmdId = m_items[static_cast<size_t>(clicked)].CommandId;
                ::PostMessageW(m_hParent, WM_COMMAND, MAKEWPARAM(cmdId, BN_CLICKED), 0);
            }
            return 0;
        }
        case WM_DPICHANGED:
            RefreshTheme();
            return 0;
        default:
            break;
        }
        return ::DefWindowProcW(m_hWnd, msg, wParam, lParam);
    }

    // =========================================================================
    // CFluentAddressBar
    // =========================================================================

    CFluentAddressBar::CFluentAddressBar() :
        m_hWnd(nullptr),
        m_hParentPanel(nullptr),
        m_hMainWindow(nullptr),
        m_hComboBox(nullptr),
        m_hTooltip(nullptr),
        m_hInst(nullptr),
        m_hIconFont(nullptr),
        m_hTextFont(nullptr),
        m_dpi(USER_DEFAULT_SCREEN_DPI),
        m_upCommandId(0),
        m_refreshCommandId(0),
        m_rcUp{},
        m_rcRefresh{},
        m_rcInputBox{},
        m_rcCopy{},
        m_hotButton(0),
        m_pressedButton(0),
        m_trackingMouse(false),
        m_copiedFeedback(false)
    {
    }

    CFluentAddressBar::~CFluentAddressBar()
    {
        Destroy();
    }

    bool CFluentAddressBar::Create(
        HWND parentPanel,
        HWND mainWindow,
        HINSTANCE hInst,
        UINT upCommandId,
        UINT refreshCommandId)
    {
        Initialize();
        m_hParentPanel = parentPanel;
        m_hMainWindow = mainWindow;
        m_hInst = hInst;
        m_upCommandId = upCommandId;
        m_refreshCommandId = refreshCommandId;

        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = CFluentAddressBar::WndProc;
        wc.hInstance = hInst;
        wc.hCursor = ::LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = kAddressBarClass;
        ::RegisterClassExW(&wc);

        m_hWnd = ::CreateWindowExW(
            0,
            kAddressBarClass,
            L"",
            WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
            0, 0, 200, 40,
            parentPanel,
            nullptr,
            hInst,
            this);

        if (!m_hWnd)
        {
            return false;
        }

        m_dpi = GetWindowDpiSafe(m_hWnd);
        UpdateFonts();

        m_hTooltip = ::CreateWindowExW(
            WS_EX_TOPMOST,
            TOOLTIPS_CLASSW,
            nullptr,
            WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP,
            CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
            m_hWnd,
            nullptr,
            hInst,
            nullptr);

        return true;
    }

    void CFluentAddressBar::Destroy()
    {
        if (m_hTooltip)
        {
            ::DestroyWindow(m_hTooltip);
            m_hTooltip = nullptr;
        }
        if (m_hWnd)
        {
            ::KillTimer(m_hWnd, kCopyFeedbackTimerId);
            ::DestroyWindow(m_hWnd);
            m_hWnd = nullptr;
        }
        if (m_hIconFont)
        {
            ::DeleteObject(m_hIconFont);
            m_hIconFont = nullptr;
        }
        if (m_hTextFont)
        {
            ::DeleteObject(m_hTextFont);
            m_hTextFont = nullptr;
        }
    }

    int CFluentAddressBar::GetPreferredHeight() const
    {
        return ScaleDpi(40, m_dpi);
    }

    void CFluentAddressBar::AttachComboBox(HWND hComboBox)
    {
        m_hComboBox = hComboBox;
        if (m_hComboBox && m_hWnd)
        {
            ::SetParent(m_hComboBox, m_hWnd);
            ::SendMessageW(m_hComboBox, WM_SETFONT, reinterpret_cast<WPARAM>(m_hTextFont), TRUE);
            FluentColors colors = GetColors();
            ::SetWindowTheme(m_hComboBox, colors.IsDark ? L"DarkMode_CFD" : L"CFD", nullptr);
        }
    }

    void CFluentAddressBar::SetCurrentPathText(const wchar_t* path)
    {
        m_currentPath = path ? path : L"";
    }

    void CFluentAddressBar::RefreshLayout(int width, int height)
    {
        if (!m_hWnd)
        {
            return;
        }
        ComputeRects(width, height);
        if (m_hComboBox && ::IsWindow(m_hComboBox))
        {
            const int comboW = (std::max)(ScaleDpi(60, m_dpi), static_cast<int>(m_rcInputBox.right - m_rcInputBox.left));
            const int comboH = ScaleDpi(26, m_dpi);
            const int comboY = m_rcInputBox.top + ((m_rcInputBox.bottom - m_rcInputBox.top) - comboH) / 2;
            ::MoveWindow(
                m_hComboBox,
                m_rcInputBox.left,
                comboY,
                comboW,
                ScaleDpi(320, m_dpi),
                TRUE);
        }
        UpdateTooltips();
        ::InvalidateRect(m_hWnd, nullptr, FALSE);
    }

    void CFluentAddressBar::RefreshTheme()
    {
        if (!m_hWnd)
        {
            return;
        }
        m_dpi = GetWindowDpiSafe(m_hWnd);
        UpdateFonts();
        if (m_hComboBox && ::IsWindow(m_hComboBox))
        {
            ::SendMessageW(m_hComboBox, WM_SETFONT, reinterpret_cast<WPARAM>(m_hTextFont), TRUE);
            FluentColors colors = GetColors();
            ::SetWindowTheme(m_hComboBox, colors.IsDark ? L"DarkMode_CFD" : L"CFD", nullptr);
        }
        RECT rc = {};
        ::GetClientRect(m_hWnd, &rc);
        RefreshLayout(rc.right - rc.left, rc.bottom - rc.top);
    }

    void CFluentAddressBar::UpdateFonts()
    {
        if (m_hIconFont)
        {
            ::DeleteObject(m_hIconFont);
        }
        if (m_hTextFont)
        {
            ::DeleteObject(m_hTextFont);
        }
        m_hIconFont = CreateIconFont(m_dpi, 14);
        m_hTextFont = CreateUIFont(m_dpi, 9, false);
    }

    void CFluentAddressBar::ComputeRects(int width, int height)
    {
        const int padX = ScaleDpi(8, m_dpi);
        const int btnSize = ScaleDpi(28, m_dpi);
        const int gap = ScaleDpi(4, m_dpi);
        const int topY = (height - btnSize) / 2;

        m_rcUp = { padX, topY, padX + btnSize, topY + btnSize };
        m_rcRefresh = { m_rcUp.right + gap, topY, m_rcUp.right + gap + btnSize, topY + btnSize };
        m_rcCopy = { width - padX - btnSize, topY, width - padX, topY + btnSize };

        const int inputLeft = m_rcRefresh.right + ScaleDpi(8, m_dpi);
        const int inputRight = (std::max)(inputLeft + ScaleDpi(60, m_dpi), static_cast<int>(m_rcCopy.left) - ScaleDpi(6, m_dpi));
        m_rcInputBox = { inputLeft, topY, inputRight, topY + btnSize };
    }

    void CFluentAddressBar::UpdateTooltips()
    {
        if (!m_hTooltip)
        {
            return;
        }
        int count = static_cast<int>(::SendMessageW(m_hTooltip, TTM_GETTOOLCOUNT, 0, 0));
        for (int i = count - 1; i >= 0; --i)
        {
            TOOLINFOW ti = {};
            ti.cbSize = sizeof(ti);
            ti.hwnd = m_hWnd;
            if (::SendMessageW(m_hTooltip, TTM_ENUMTOOLSW, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(&ti)))
            {
                ::SendMessageW(m_hTooltip, TTM_DELTOOLW, 0, reinterpret_cast<LPARAM>(&ti));
            }
        }

        auto AddTip = [&](UINT_PTR id, const RECT& rc, const wchar_t* text)
        {
            TOOLINFOW ti = {};
            ti.cbSize = sizeof(ti);
            ti.uFlags = TTF_SUBCLASS;
            ti.hwnd = m_hWnd;
            ti.uId = id;
            ti.rect = rc;
            ti.lpszText = const_cast<LPWSTR>(text);
            ::SendMessageW(m_hTooltip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&ti));
        };

        AddTip(1, m_rcUp, L"返回上一级 (Backspace)");
        AddTip(2, m_rcRefresh, L"刷新列表 (Ctrl+R)");
        AddTip(3, m_rcCopy, m_copiedFeedback ? L"已复制路径" : L"复制当前路径");
    }

    int CFluentAddressBar::HitTestButton(int x, int y) const
    {
        POINT pt = { x, y };
        if (::PtInRect(&m_rcUp, pt)) return 1;
        if (::PtInRect(&m_rcRefresh, pt)) return 2;
        if (::PtInRect(&m_rcCopy, pt)) return 3;
        return 0;
    }

    void CFluentAddressBar::CopyPathToClipboard()
    {
        std::wstring textToCopy = m_currentPath;
        if (textToCopy.empty() && m_hComboBox)
        {
            int len = ::GetWindowTextLengthW(m_hComboBox);
            if (len > 0)
            {
                textToCopy.resize(static_cast<size_t>(len));
                ::GetWindowTextW(m_hComboBox, &textToCopy[0], len + 1);
            }
        }
        if (textToCopy.empty())
        {
            return;
        }
        if (::OpenClipboard(m_hWnd))
        {
            ::EmptyClipboard();
            size_t bytes = (textToCopy.size() + 1) * sizeof(wchar_t);
            HGLOBAL hMem = ::GlobalAlloc(GMEM_MOVEABLE, bytes);
            if (hMem)
            {
                void* p = ::GlobalLock(hMem);
                if (p)
                {
                    ::memcpy(p, textToCopy.c_str(), bytes);
                    ::GlobalUnlock(hMem);
                    ::SetClipboardData(CF_UNICODETEXT, hMem);
                }
            }
            ::CloseClipboard();
        }
        m_copiedFeedback = true;
        UpdateTooltips();
        ::InvalidateRect(m_hWnd, &m_rcCopy, FALSE);
        ::SetTimer(m_hWnd, kCopyFeedbackTimerId, 1400, nullptr);
    }

    void CFluentAddressBar::OnPaint()
    {
        PAINTSTRUCT ps = {};
        HDC hdc = ::BeginPaint(m_hWnd, &ps);

        RECT rcClient = {};
        ::GetClientRect(m_hWnd, &rcClient);
        const int w = rcClient.right - rcClient.left;
        const int h = rcClient.bottom - rcClient.top;
        if (w <= 0 || h <= 0)
        {
            ::EndPaint(m_hWnd, &ps);
            return;
        }

        HDC memDC = ::CreateCompatibleDC(hdc);
        HBITMAP memBmp = ::CreateCompatibleBitmap(hdc, w, h);
        HBITMAP oldBmp = static_cast<HBITMAP>(::SelectObject(memDC, memBmp));

        const FluentColors colors = GetColors();
        FillSolidRect(memDC, rcClient, colors.SecondaryBg);
        DrawHorizontalLine(memDC, 0, w, h - 1, colors.BorderSubtle);

        ::SetBkMode(memDC, TRANSPARENT);
        HFONT oldFont = static_cast<HFONT>(::SelectObject(memDC, m_hIconFont));
        const float radius = static_cast<float>(ScaleDpi(5, m_dpi));

        auto DrawIconButton = [&](const RECT& rc, int btnId, wchar_t glyph, COLORREF customColor)
        {
            const bool isHot = (m_hotButton == btnId);
            const bool isPressed = (m_pressedButton == btnId);
            if (isPressed)
            {
                FillRoundedRect(memDC, rc, radius, colors.PressedBg);
            }
            else if (isHot)
            {
                FillRoundedRect(memDC, rc, radius, colors.HoverBg);
            }
            COLORREF fg = (customColor != CLR_INVALID) ? customColor : (isHot ? colors.Accent : colors.TextPrimary);
            ::SetTextColor(memDC, fg);
            RECT rcGlyph = rc;
            if (isPressed) ::OffsetRect(&rcGlyph, 0, 1);
            wchar_t s[2] = { glyph, L'\0' };
            ::DrawTextW(memDC, s, 1, &rcGlyph, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        };

        // Up-level, Refresh, Copy Path buttons
        DrawIconButton(m_rcUp, 1, L'\xE74A', CLR_INVALID);
        DrawIconButton(m_rcRefresh, 2, L'\xE72C', CLR_INVALID);
        DrawIconButton(
            m_rcCopy,
            3,
            m_copiedFeedback ? L'\xE73E' : L'\xE8C8',
            m_copiedFeedback ? colors.Success : CLR_INVALID);

        // ComboBoxEx uses native Win11 CFD/DarkMode_CFD theme directly without double border

        ::SelectObject(memDC, oldFont);
        ::BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
        ::SelectObject(memDC, oldBmp);
        ::DeleteObject(memBmp);
        ::DeleteDC(memDC);
        ::EndPaint(m_hWnd, &ps);
    }

    LRESULT CALLBACK CFluentAddressBar::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        CFluentAddressBar* self = reinterpret_cast<CFluentAddressBar*>(::GetWindowLongPtrW(hWnd, GWLP_USERDATA));
        if (msg == WM_NCCREATE)
        {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            self = static_cast<CFluentAddressBar*>(cs->lpCreateParams);
            self->m_hWnd = hWnd;
            ::SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            return ::DefWindowProcW(hWnd, msg, wParam, lParam);
        }
        if (self)
        {
            return self->HandleMessage(msg, wParam, lParam);
        }
        return ::DefWindowProcW(hWnd, msg, wParam, lParam);
    }

    LRESULT CFluentAddressBar::HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam)
    {
        switch (msg)
        {
        case WM_ERASEBKGND:
            return 1;
        case WM_SIZE:
            RefreshLayout(LOWORD(lParam), HIWORD(lParam));
            return 0;
        case WM_PAINT:
            OnPaint();
            return 0;
        case WM_COMMAND:
            // Forward ComboBox notifications to parent CPanel!
            if (m_hParentPanel)
            {
                return ::SendMessageW(m_hParentPanel, msg, wParam, lParam);
            }
            break;
        case WM_NOTIFY:
            // Forward ComboBoxEx notifications to parent CPanel!
            if (m_hParentPanel)
            {
                return ::SendMessageW(m_hParentPanel, msg, wParam, lParam);
            }
            break;
        case WM_MOUSEMOVE:
        {
            if (!m_trackingMouse)
            {
                TRACKMOUSEEVENT tme = {};
                tme.cbSize = sizeof(tme);
                tme.dwFlags = TME_LEAVE;
                tme.hwndTrack = m_hWnd;
                ::TrackMouseEvent(&tme);
                m_trackingMouse = true;
            }
            int btn = HitTestButton(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (btn != m_hotButton)
            {
                m_hotButton = btn;
                ::InvalidateRect(m_hWnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_MOUSELEAVE:
            m_trackingMouse = false;
            if (m_hotButton != 0 || m_pressedButton != 0)
            {
                m_hotButton = 0;
                m_pressedButton = 0;
                ::InvalidateRect(m_hWnd, nullptr, FALSE);
            }
            return 0;
        case WM_LBUTTONDOWN:
        {
            int btn = HitTestButton(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (btn != 0)
            {
                m_pressedButton = btn;
                ::SetCapture(m_hWnd);
                ::InvalidateRect(m_hWnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_LBUTTONUP:
        {
            if (::GetCapture() == m_hWnd)
            {
                ::ReleaseCapture();
            }
            int btn = HitTestButton(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            int clicked = m_pressedButton;
            m_pressedButton = 0;
            ::InvalidateRect(m_hWnd, nullptr, FALSE);
            if (clicked != 0 && clicked == btn)
            {
                if (clicked == 1 && m_hParentPanel)
                {
                    ::PostMessageW(m_hParentPanel, WM_COMMAND, MAKEWPARAM(m_upCommandId, BN_CLICKED), 0);
                }
                else if (clicked == 2 && m_hMainWindow)
                {
                    ::PostMessageW(m_hMainWindow, WM_COMMAND, MAKEWPARAM(m_refreshCommandId, BN_CLICKED), 0);
                }
                else if (clicked == 3)
                {
                    CopyPathToClipboard();
                }
            }
            return 0;
        }
        case WM_TIMER:
            if (wParam == kCopyFeedbackTimerId)
            {
                ::KillTimer(m_hWnd, kCopyFeedbackTimerId);
                m_copiedFeedback = false;
                UpdateTooltips();
                ::InvalidateRect(m_hWnd, &m_rcCopy, FALSE);
                return 0;
            }
            break;
        default:
            break;
        }
        return ::DefWindowProcW(m_hWnd, msg, wParam, lParam);
    }

    // =========================================================================
    // CFluentStatusBar
    // =========================================================================

    CFluentStatusBar::CFluentStatusBar() :
        m_hWnd(nullptr),
        m_hInst(nullptr),
        m_hFont(nullptr),
        m_dpi(USER_DEFAULT_SCREEN_DPI)
    {
    }

    CFluentStatusBar::~CFluentStatusBar()
    {
        Destroy();
    }

    bool CFluentStatusBar::Create(HWND parentWnd, HINSTANCE hInst)
    {
        Initialize();
        m_hInst = hInst;

        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = CFluentStatusBar::WndProc;
        wc.hInstance = hInst;
        wc.hCursor = ::LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = kStatusBarClass;
        ::RegisterClassExW(&wc);

        m_hWnd = ::CreateWindowExW(
            0,
            kStatusBarClass,
            L"",
            WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
            0, 0, 200, 28,
            parentWnd,
            nullptr,
            hInst,
            this);

        if (!m_hWnd)
        {
            return false;
        }

        m_dpi = GetWindowDpiSafe(m_hWnd);
        UpdateFonts();
        return true;
    }

    void CFluentStatusBar::Destroy()
    {
        if (m_hWnd)
        {
            ::DestroyWindow(m_hWnd);
            m_hWnd = nullptr;
        }
        if (m_hFont)
        {
            ::DeleteObject(m_hFont);
            m_hFont = nullptr;
        }
    }

    int CFluentStatusBar::GetPreferredHeight() const
    {
        return ScaleDpi(28, m_dpi);
    }

    void CFluentStatusBar::SetText(int partIndex, const wchar_t* text)
    {
        if (partIndex < 0 || partIndex >= 4)
        {
            return;
        }
        std::wstring newText = text ? text : L"";
        if (m_parts[partIndex] != newText)
        {
            m_parts[partIndex] = std::move(newText);
            if (m_hWnd)
            {
                ::InvalidateRect(m_hWnd, nullptr, FALSE);
            }
        }
    }

    void CFluentStatusBar::RefreshTheme()
    {
        if (!m_hWnd)
        {
            return;
        }
        m_dpi = GetWindowDpiSafe(m_hWnd);
        UpdateFonts();
        ::InvalidateRect(m_hWnd, nullptr, FALSE);
    }

    void CFluentStatusBar::UpdateFonts()
    {
        if (m_hFont)
        {
            ::DeleteObject(m_hFont);
        }
        m_hFont = CreateUIFont(m_dpi, 9, false);
    }

    void CFluentStatusBar::OnPaint()
    {
        PAINTSTRUCT ps = {};
        HDC hdc = ::BeginPaint(m_hWnd, &ps);

        RECT rcClient = {};
        ::GetClientRect(m_hWnd, &rcClient);
        const int w = rcClient.right - rcClient.left;
        const int h = rcClient.bottom - rcClient.top;
        if (w <= 0 || h <= 0)
        {
            ::EndPaint(m_hWnd, &ps);
            return;
        }

        HDC memDC = ::CreateCompatibleDC(hdc);
        HBITMAP memBmp = ::CreateCompatibleBitmap(hdc, w, h);
        HBITMAP oldBmp = static_cast<HBITMAP>(::SelectObject(memDC, memBmp));

        const FluentColors colors = GetColors();
        FillSolidRect(memDC, rcClient, colors.ChromeBg);
        DrawHorizontalLine(memDC, 0, w, 0, colors.BorderSubtle);

        ::SetBkMode(memDC, TRANSPARENT);
        HFONT oldFont = static_cast<HFONT>(::SelectObject(memDC, m_hFont));
        ::SetTextColor(memDC, colors.TextSecondary);

        const int padX = ScaleDpi(12, m_dpi);
        const int divPadY = ScaleDpi(6, m_dpi);
        const int colWidths[3] = {
            ScaleDpi(210, m_dpi),
            ScaleDpi(130, m_dpi),
            ScaleDpi(130, m_dpi)
        };

        int x = padX;
        for (int i = 0; i < 4; ++i)
        {
            int rightEdge = (i < 3) ? (x + colWidths[i]) : (w - padX);
            if (rightEdge > w - padX)
            {
                rightEdge = w - padX;
            }
            if (x < rightEdge)
            {
                RECT rcText = { x, 1, rightEdge - ScaleDpi(8, m_dpi), h };
                ::DrawTextW(
                    memDC,
                    m_parts[i].c_str(),
                    static_cast<int>(m_parts[i].size()),
                    &rcText,
                    DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            }
            if (i < 3 && rightEdge < w - padX)
            {
                DrawVerticalLine(memDC, rightEdge, divPadY, h - divPadY, colors.BorderControl);
                x = rightEdge + ScaleDpi(10, m_dpi);
            }
        }

        ::SelectObject(memDC, oldFont);
        ::BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
        ::SelectObject(memDC, oldBmp);
        ::DeleteObject(memBmp);
        ::DeleteDC(memDC);
        ::EndPaint(m_hWnd, &ps);
    }

    LRESULT CALLBACK CFluentStatusBar::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        CFluentStatusBar* self = reinterpret_cast<CFluentStatusBar*>(::GetWindowLongPtrW(hWnd, GWLP_USERDATA));
        if (msg == WM_NCCREATE)
        {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            self = static_cast<CFluentStatusBar*>(cs->lpCreateParams);
            self->m_hWnd = hWnd;
            ::SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            return ::DefWindowProcW(hWnd, msg, wParam, lParam);
        }
        if (self)
        {
            return self->HandleMessage(msg, wParam, lParam);
        }
        return ::DefWindowProcW(hWnd, msg, wParam, lParam);
    }

    LRESULT CFluentStatusBar::HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam)
    {
        switch (msg)
        {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT:
            OnPaint();
            return 0;
        case WM_SIZE:
            ::InvalidateRect(m_hWnd, nullptr, FALSE);
            return 0;
        default:
            break;
        }
        return ::DefWindowProcW(m_hWnd, msg, wParam, lParam);
    }
}
