#pragma once
// Colours, fonts, sizes and the flat button style of the window.

#include <windows.h>

namespace Theme {

    const COLORREF Header      = RGB(30, 58, 95);
    const COLORREF HeaderText  = RGB(255, 255, 255);
    const COLORREF HeaderSub   = RGB(196, 208, 226);
    const COLORREF Page        = RGB(243, 245, 249);
    const COLORREF Panel       = RGB(255, 255, 255);
    const COLORREF PanelBorder = RGB(206, 213, 224);
    const COLORREF Accent      = RGB(232, 238, 248);
    const COLORREF Details     = RGB(248, 249, 252);
    const COLORREF Text        = RGB(33, 37, 41);
    const COLORREF Label       = RGB(30, 58, 95);
    const COLORREF Good        = RGB(22, 120, 58);
    const COLORREF Bad         = RGB(185, 28, 45);
    const COLORREF Button      = RGB(30, 58, 95);
    const COLORREF ButtonDown  = RGB(16, 34, 58);
    const COLORREF ButtonOff   = RGB(150, 160, 176);
    const COLORREF ButtonText  = RGB(255, 255, 255);

    // Size of the window's inside area, in design pixels (before screen scaling)
    const int Width  = 1180;
    const int Height = 700;

    void Init();                                   // reads the screen scaling (DPI)
    int S(int designPixels);                       // design pixels -> screen pixels
    HFONT Font(int points, bool bold, const wchar_t* face = L"Segoe UI");
    void Fill(HDC dc, const RECT& r, COLORREF color);
    void Frame(HDC dc, const RECT& r, COLORREF color);
    void DrawButton(const DRAWITEMSTRUCT* item);   // for BS_OWNERDRAW buttons
}
