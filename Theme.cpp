#include "Theme.h"

namespace {
    double scale = 1.0;
}

namespace Theme {

    void Init() {
        HDC screen = GetDC(nullptr);
        int dpi = GetDeviceCaps(screen, LOGPIXELSY);
        ReleaseDC(nullptr, screen);
        scale = dpi / 96.0;

        // Keep the whole window on the screen
        RECT work;
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
        double fitWidth = (work.right - work.left - 40) / (double)Width;
        double fitHeight = (work.bottom - work.top - 60) / (double)Height;
        if (scale > fitWidth)
            scale = fitWidth;
        if (scale > fitHeight)
            scale = fitHeight;
        if (scale < 0.6)
            scale = 0.6;
    }

    int S(int designPixels) {
        return (int)(designPixels * scale + 0.5);
    }

    HFONT Font(int points, bool bold, const wchar_t* face) {
        int height = -(int)(points * 96.0 / 72.0 * scale + 0.5);
        return CreateFontW(height, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
    }

    void Fill(HDC dc, const RECT& r, COLORREF color) {
        HBRUSH brush = CreateSolidBrush(color);
        FillRect(dc, &r, brush);
        DeleteObject(brush);
    }

    void Frame(HDC dc, const RECT& r, COLORREF color) {
        HBRUSH brush = CreateSolidBrush(color);
        FrameRect(dc, &r, brush);
        DeleteObject(brush);
    }

    void DrawButton(const DRAWITEMSTRUCT* item) {
        HDC dc = item->hDC;
        RECT r = item->rcItem;
        bool pressed = (item->itemState & ODS_SELECTED) != 0;
        bool disabled = (item->itemState & ODS_DISABLED) != 0;

        Fill(dc, r, disabled ? ButtonOff : (pressed ? ButtonDown : Button));

        wchar_t text[64] = L"";
        GetWindowTextW(item->hwndItem, text, 64);
        HFONT font = (HFONT)SendMessageW(item->hwndItem, WM_GETFONT, 0, 0);
        HGDIOBJ oldFont = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, ButtonText);
        DrawTextW(dc, text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(dc, oldFont);

        if (item->itemState & ODS_FOCUS) {
            RECT focus = r;
            InflateRect(&focus, -S(4), -S(4));
            DrawFocusRect(dc, &focus);
        }
    }
}
