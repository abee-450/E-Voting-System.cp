#pragma once
// The main window: header, Cast Vote panel (left), Verify Receipt / Ballot Box / Results panel (right)
// and the buttons at the bottom.

#include <windows.h>
#include <string>
#include <vector>

class MainWindow {
public:
    bool Create(HINSTANCE instance, int showCommand);
    HWND Handle() const { return hwnd; }

private:
    static const int MAX_CHOICES = 8;

    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    void CreateControls();
    HWND Make(const wchar_t* type, const wchar_t* text, DWORD style, int x, int y, int w, int h,
              int id, HFONT font, DWORD exStyle = 0);
    void Paint();
    LRESULT ColorStatic(HDC dc, HWND control);
    void OnCommand(int id, int code);

    // Button actions
    void OnShowBallot();
    void OnCastVote();
    void OnVerifyReceipt();
    void OnBallotBoxCheck();
    void OnResults();
    void OnClearForm();

    // Helpers
    void HideBallot();
    void SetMessage(const std::wstring& text, COLORREF color);
    void SetStatus(const std::wstring& text, COLORREF color);
    void SetDetails(const std::string& text);
    void SetTable(const std::wstring& title, const std::vector<std::pair<std::wstring, int>>& columns);
    void AddTableRow(const std::vector<std::wstring>& cells);
    std::wstring GetText(HWND control) const;

    HINSTANCE instance = nullptr;
    HWND hwnd = nullptr;

    // Left panel: STEP 1 cast vote
    HWND voterIdEdit = nullptr;
    HWND messageLabel = nullptr;
    HWND ballotLabel = nullptr;
    HWND choices[MAX_CHOICES] = {};
    HWND receiptTitle = nullptr;
    HWND receiptCode = nullptr;
    HWND receiptVoter = nullptr;

    // Right panel: STEP 2 verify receipt, STEP 3 / 4 table
    HWND verifyIdEdit = nullptr;
    HWND verifyCodeEdit = nullptr;
    HWND tableTitle = nullptr;
    HWND table = nullptr;
    HWND statusLabel = nullptr;
    HWND details = nullptr;

    // Bottom buttons
    HWND resultsButton = nullptr;

    std::vector<HWND> sectionLabels;

    HFONT titleFont = nullptr, subtitleFont = nullptr, sectionFont = nullptr, labelFont = nullptr;
    HFONT textFont = nullptr, bigFont = nullptr, buttonFont = nullptr, monoFont = nullptr;
    HBRUSH panelBrush = nullptr, accentBrush = nullptr, detailsBrush = nullptr;

    COLORREF messageColor = RGB(0, 0, 0);
    COLORREF statusColor = RGB(0, 0, 0);

    // The ballot that is on screen
    bool ballotOpen = false;
    std::string ballotVoterId;
    std::vector<std::string> ballotNames;

    // STEP 4 allows 3 PIN attempts, like main()
    int wrongPinTries = 0;
    bool resultsLocked = false;
};
