#include "PinDialog.h"
#include "Theme.h"

#include <vector>

namespace {

    const wchar_t* PIN_CLASS = L"EVotingPinDialog";
    const int ID_PIN_EDIT = 201;

    struct PinState {
        HWND edit = nullptr;
        std::wstring pin;
        bool ok = false;
        bool done = false;
        HBRUSH panel = nullptr;
    };

    LRESULT CALLBACK PinProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (msg == WM_NCCREATE) {
            CREATESTRUCTW* cs = (CREATESTRUCTW*)lParam;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)cs->lpCreateParams);
            return DefWindowProcW(hwnd, msg, wParam, lParam);
        }

        PinState* state = (PinState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
        switch (msg) {
        case WM_COMMAND:
            if (state && LOWORD(wParam) == IDOK) {
                int length = GetWindowTextLengthW(state->edit);
                std::vector<wchar_t> buffer(length + 1);
                GetWindowTextW(state->edit, buffer.data(), length + 1);
                state->pin = buffer.data();
                state->ok = true;
                state->done = true;
                return 0;
            }
            if (state && LOWORD(wParam) == IDCANCEL) {
                state->done = true;
                return 0;
            }
            break;
        case WM_CLOSE:
            if (state)
                state->done = true;
            return 0;
        case WM_CTLCOLORSTATIC:
            if (state) {
                SetBkColor((HDC)wParam, Theme::Panel);
                SetTextColor((HDC)wParam, Theme::Label);
                return (LRESULT)state->panel;
            }
            break;
        case WM_DRAWITEM:
            Theme::DrawButton((const DRAWITEMSTRUCT*)lParam);
            return TRUE;
        }
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

bool AskAdminPin(HWND owner, const std::wstring& title, const std::wstring& prompt, std::wstring& pin) {
    HINSTANCE instance = (HINSTANCE)GetWindowLongPtrW(owner, GWLP_HINSTANCE);

    static bool registered = false;
    if (!registered) {
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = PinProc;
        wc.hInstance = instance;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
        wc.lpszClassName = PIN_CLASS;
        RegisterClassExW(&wc);
        registered = true;
    }

    PinState state;
    state.panel = CreateSolidBrush(Theme::Panel);
    HFONT labelFont = Theme::Font(10, true);
    HFONT editFont = Theme::Font(12, false);
    HFONT buttonFont = Theme::Font(9, true);

    using Theme::S;
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU;
    DWORD exStyle = WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT;
    RECT size = { 0, 0, S(400), S(170) };
    AdjustWindowRectEx(&size, style, FALSE, exStyle);
    int width = size.right - size.left;
    int height = size.bottom - size.top;

    RECT ownerRect;
    GetWindowRect(owner, &ownerRect);
    int x = ownerRect.left + (ownerRect.right - ownerRect.left - width) / 2;
    int y = ownerRect.top + (ownerRect.bottom - ownerRect.top - height) / 2;

    HWND dialog = CreateWindowExW(exStyle, PIN_CLASS, title.c_str(), style, x, y, width, height,
                                  owner, nullptr, instance, &state);

    HWND label = CreateWindowExW(0, L"STATIC", prompt.c_str(), WS_CHILD | WS_VISIBLE,
                                 S(24), S(18), S(352), S(44), dialog, nullptr, instance, nullptr);
    state.edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                 WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_PASSWORD | ES_NUMBER | ES_AUTOHSCROLL,
                                 S(24), S(66), S(352), S(32), dialog, (HMENU)(INT_PTR)ID_PIN_EDIT, instance, nullptr);
    HWND okButton = CreateWindowExW(0, L"BUTTON", L"OK", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                                    S(156), S(116), S(106), S(34), dialog, (HMENU)(INT_PTR)IDOK, instance, nullptr);
    HWND cancelButton = CreateWindowExW(0, L"BUTTON", L"CANCEL", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                                        S(270), S(116), S(106), S(34), dialog, (HMENU)(INT_PTR)IDCANCEL, instance, nullptr);
    SendMessageW(label, WM_SETFONT, (WPARAM)labelFont, TRUE);
    SendMessageW(state.edit, WM_SETFONT, (WPARAM)editFont, TRUE);
    SendMessageW(state.edit, EM_LIMITTEXT, 9, 0);
    SendMessageW(okButton, WM_SETFONT, (WPARAM)buttonFont, TRUE);
    SendMessageW(cancelButton, WM_SETFONT, (WPARAM)buttonFont, TRUE);

    EnableWindow(owner, FALSE);
    ShowWindow(dialog, SW_SHOW);
    SetFocus(state.edit);

    MSG msg;
    bool quit = false;
    while (!state.done) {
        if (GetMessageW(&msg, nullptr, 0, 0) <= 0) {
            quit = true;
            break;
        }
        if (!IsDialogMessageW(dialog, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    EnableWindow(owner, TRUE);
    DestroyWindow(dialog);
    SetActiveWindow(owner);
    if (quit)
        PostQuitMessage((int)msg.wParam);

    DeleteObject(labelFont);
    DeleteObject(editFont);
    DeleteObject(buttonFont);
    DeleteObject(state.panel);

    pin = state.pin;
    return state.ok;
}
