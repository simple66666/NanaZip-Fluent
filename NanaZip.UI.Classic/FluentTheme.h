/*
 * PROJECT:    NanaZip (Fluent UI Modernization)
 * FILE:       FluentTheme.h
 * PURPOSE:    Unified Windows 11 Fluent Design + 2345 Classic Layout UI Module
 */

#ifndef NANAZIP_FLUENT_THEME_H
#define NANAZIP_FLUENT_THEME_H

#include <Windows.h>
#include <CommCtrl.h>
#include <string>
#include <vector>

namespace NanaZipFluent
{
    struct FluentColors
    {
        bool IsDark;
        COLORREF Accent;
        COLORREF AccentHover;
        COLORREF AccentPressed;
        COLORREF AccentSubtle;

        COLORREF ChromeBg;
        COLORREF SurfaceBg;
        COLORREF SecondaryBg;

        COLORREF HoverBg;
        COLORREF PressedBg;

        COLORREF BorderSubtle;
        COLORREF BorderControl;
        COLORREF BorderFocus;

        COLORREF TextPrimary;
        COLORREF TextSecondary;
        COLORREF TextDisabled;

        COLORREF Success;
        COLORREF Warning;
        COLORREF Danger;
    };

    void Initialize();
    void Uninitialize();

    bool IsSystemDarkMode();
    FluentColors GetColors();

    int ScaleDpi(int value, UINT dpi);
    UINT GetWindowDpiSafe(HWND hWnd);

    HFONT CreateUIFont(UINT dpi, int pointSize, bool bold = false);
    HFONT CreateIconFont(UINT dpi, int pixelSize);

    void ApplyFluentWindowChrome(HWND hWnd);
    void ApplyFluentListViewStyle(HWND hListView);
    void ApplyFluentDialogTheme(HWND hDlg);

    enum class ToolBarAccent
    {
        Default = 0,
        Primary,
        Success,
        Danger
    };

    struct ToolBarItem
    {
        UINT CommandId;
        bool IsSeparator;
        bool IsRightAligned;
        bool Enabled;
        ToolBarAccent Accent;
        wchar_t IconGlyph;
        std::wstring Label;
        std::wstring Tooltip;
        RECT Bounds;
    };

    class CFluentToolBar
    {
    public:
        CFluentToolBar();
        ~CFluentToolBar();

        bool Create(HWND parentWnd, HINSTANCE hInst);
        void Destroy();
        HWND GetHwnd() const { return m_hWnd; }
        int GetPreferredHeight() const;

        void ClearItems();
        void AddButton(
            UINT commandId,
            wchar_t iconGlyph,
            const wchar_t* label,
            const wchar_t* tooltip,
            ToolBarAccent accent = ToolBarAccent::Default,
            bool rightAligned = false);
        void AddSeparator();
        void SetButtonEnabled(UINT commandId, bool enabled);
        void RefreshLayout();
        void RefreshTheme();

    private:
        static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
        LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);
        void UpdateFonts();
        void ComputeLayout(int width, int height);
        void UpdateTooltips();
        int HitTest(int x, int y) const;
        void OnPaint();

        HWND m_hWnd;
        HWND m_hParent;
        HWND m_hTooltip;
        HINSTANCE m_hInst;
        HFONT m_hLabelFont;
        HFONT m_hIconFont;
        UINT m_dpi;
        int m_hotIndex;
        int m_pressedIndex;
        bool m_trackingMouse;
        std::vector<ToolBarItem> m_items;
    };

    class CFluentAddressBar
    {
    public:
        CFluentAddressBar();
        ~CFluentAddressBar();

        bool Create(
            HWND parentPanel,
            HWND mainWindow,
            HINSTANCE hInst,
            UINT upCommandId,
            UINT refreshCommandId);
        void Destroy();
        HWND GetHwnd() const { return m_hWnd; }
        int GetPreferredHeight() const;

        void AttachComboBox(HWND hComboBox);
        void SetCurrentPathText(const wchar_t* path);
        void RefreshLayout(int width, int height);
        void RefreshTheme();

    private:
        static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
        LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);
        void UpdateFonts();
        void ComputeRects(int width, int height);
        void UpdateTooltips();
        int HitTestButton(int x, int y) const;
        void CopyPathToClipboard();
        void OnPaint();

        HWND m_hWnd;
        HWND m_hParentPanel;
        HWND m_hMainWindow;
        HWND m_hComboBox;
        HWND m_hTooltip;
        HINSTANCE m_hInst;
        HFONT m_hIconFont;
        HFONT m_hTextFont;
        UINT m_dpi;
        UINT m_upCommandId;
        UINT m_refreshCommandId;
        std::wstring m_currentPath;

        RECT m_rcUp;
        RECT m_rcRefresh;
        RECT m_rcInputBox;
        RECT m_rcCopy;

        int m_hotButton;     // 0=none, 1=up, 2=refresh, 3=copy
        int m_pressedButton; // 0=none, 1=up, 2=refresh, 3=copy
        bool m_trackingMouse;
        bool m_copiedFeedback;
    };

    class CFluentStatusBar
    {
    public:
        CFluentStatusBar();
        ~CFluentStatusBar();

        bool Create(HWND parentWnd, HINSTANCE hInst);
        void Destroy();
        HWND GetHwnd() const { return m_hWnd; }
        int GetPreferredHeight() const;

        void SetText(int partIndex, const wchar_t* text);
        void RefreshTheme();

    private:
        static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
        LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);
        void UpdateFonts();
        void OnPaint();

        HWND m_hWnd;
        HINSTANCE m_hInst;
        HFONT m_hFont;
        UINT m_dpi;
        std::wstring m_parts[4];
    };
}

#endif // NANAZIP_FLUENT_THEME_H
