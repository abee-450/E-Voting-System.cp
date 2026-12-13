#include "MainWindow.h"
#include "BackendBridge.h"
#include "ExcelExport.h"
#include "PinDialog.h"
#include "TextUtil.h"
#include "Theme.h"

#include <commctrl.h>

using Theme::S;

namespace {

    const wchar_t* MAIN_CLASS = L"EVotingMainWindow";

    enum ControlId {
        ID_VOTER_ID = 101,
        ID_SHOW_BALLOT,
        ID_VERIFY_ID,
        ID_VERIFY_CODE,
        ID_VERIFY,
        ID_TABLE,
        ID_DETAILS,
        ID_CAST_VOTE,
        ID_BOX_CHECK,
        ID_RESULTS,
        ID_CLEAR,
        ID_EXIT,
        ID_CHOICE_FIRST = 150
    };

    const wchar_t* START_MESSAGE = L"Enter your Voter ID and press SHOW BALLOT.";

    // Layout, in design pixels
    const RECT HEADER      = { 0, 0, Theme::Width, 100 };
    const RECT LEFT_PANEL  = { 30, 120, 430, 600 };
    const RECT RIGHT_PANEL = { 450, 120, 1150, 600 };
    const RECT RECEIPT_BOX = { 50, 482, 410, 582 };

    RECT Scaled(const RECT& r) {
        RECT s = { S(r.left), S(r.top), S(r.right), S(r.bottom) };
        return s;
    }
}

bool MainWindow::Create(HINSTANCE inst, int showCommand) {
    instance = inst;

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wc.lpszClassName = MAIN_CLASS;
    if (!RegisterClassExW(&wc))
        return false;

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    DWORD exStyle = WS_EX_CONTROLPARENT;
    RECT size = { 0, 0, S(Theme::Width), S(Theme::Height) };
    AdjustWindowRectEx(&size, style, FALSE, exStyle);
    int width = size.right - size.left;
    int height = size.bottom - size.top;

    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int x = work.left + (work.right - work.left - width) / 2;
    int y = work.top + (work.bottom - work.top - height) / 2;
    if (y < work.top)
        y = work.top;

    hwnd = CreateWindowExW(exStyle, MAIN_CLASS, L"Electronic Voting System | Election Management", style,
                           x, y, width, height, nullptr, nullptr, instance, this);
    if (!hwnd)
        return false;

    ShowWindow(hwnd, showCommand);
    UpdateWindow(hwnd);
    SetFocus(voterIdEdit);
    return true;
}

LRESULT CALLBACK MainWindow::WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    MainWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        CREATESTRUCTW* cs = (CREATESTRUCTW*)lParam;
        self = (MainWindow*)cs->lpCreateParams;
        self->hwnd = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)self);
    }
    else {
        self = (MainWindow*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    }
    if (self)
        return self->HandleMessage(msg, wParam, lParam);
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT MainWindow::HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        CreateControls();
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
        Paint();
        return 0;

    case WM_CTLCOLORSTATIC:
        return ColorStatic((HDC)wParam, (HWND)lParam);

    case WM_DRAWITEM:
        Theme::DrawButton((const DRAWITEMSTRUCT*)lParam);
        return TRUE;

    case WM_COMMAND:
        OnCommand(LOWORD(wParam), HIWORD(wParam));
        return 0;

    case WM_DESTROY: {
        HFONT fonts[] = { titleFont, subtitleFont, sectionFont, labelFont, textFont, bigFont, buttonFont, monoFont };
        for (HFONT f : fonts)
            DeleteObject(f);
        DeleteObject(panelBrush);
        DeleteObject(accentBrush);
        DeleteObject(detailsBrush);
        PostQuitMessage(0);
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

HWND MainWindow::Make(const wchar_t* type, const wchar_t* text, DWORD style, int x, int y, int w, int h,
                      int id, HFONT font, DWORD exStyle) {
    HWND control = CreateWindowExW(exStyle, type, text, WS_CHILD | WS_VISIBLE | style,
                                   S(x), S(y), S(w), S(h), hwnd, (HMENU)(INT_PTR)id, instance, nullptr);
    SendMessageW(control, WM_SETFONT, (WPARAM)font, TRUE);
    return control;
}

void MainWindow::CreateControls() {
    titleFont    = Theme::Font(26, true, L"Georgia");
    subtitleFont = Theme::Font(9, false);
    sectionFont  = Theme::Font(11, true);
    labelFont    = Theme::Font(9, true);
    textFont     = Theme::Font(10, false);
    bigFont      = Theme::Font(18, true);
    buttonFont   = Theme::Font(9, true);
    monoFont     = Theme::Font(9, false, L"Consolas");

    panelBrush   = CreateSolidBrush(Theme::Panel);
    accentBrush  = CreateSolidBrush(Theme::Accent);
    detailsBrush = CreateSolidBrush(Theme::Details);

    const DWORD inputStyle = WS_TABSTOP | ES_AUTOHSCROLL | ES_NUMBER;

    // ---------- Left panel: STEP 1 CAST YOUR VOTE ----------
    sectionLabels.push_back(Make(L"STATIC", L"STEP 1: CAST YOUR VOTE", 0, 50, 136, 360, 24, 0, sectionFont));
    sectionLabels.push_back(Make(L"STATIC", L"Voter ID", 0, 50, 172, 200, 20, 0, labelFont));
    voterIdEdit = Make(L"EDIT", L"", inputStyle, 50, 194, 222, 30, ID_VOTER_ID, textFont, WS_EX_CLIENTEDGE);
    SendMessageW(voterIdEdit, EM_LIMITTEXT, 9, 0);
    Make(L"BUTTON", L"SHOW BALLOT", WS_TABSTOP | BS_OWNERDRAW, 282, 194, 128, 30, ID_SHOW_BALLOT, buttonFont);

    messageLabel = Make(L"STATIC", L"", 0, 50, 234, 360, 64, 0, textFont);
    ballotLabel = Make(L"STATIC", L"BALLOT (names appear in random order)", 0, 50, 304, 360, 20, 0, labelFont);
    sectionLabels.push_back(ballotLabel);
    for (int i = 0; i < MAX_CHOICES; i++) {
        choices[i] = Make(L"BUTTON", L"", BS_AUTORADIOBUTTON | WS_TABSTOP | (i == 0 ? WS_GROUP : 0),
                          60, 330, 340, 28, ID_CHOICE_FIRST + i, textFont);
        ShowWindow(choices[i], SW_HIDE);
    }

    receiptTitle = Make(L"STATIC", L"VOTE RECEIPT", 0, 66, 492, 320, 20, 0, labelFont);
    receiptCode = Make(L"STATIC", L"-----", 0, 66, 514, 330, 38, 0, bigFont);
    receiptVoter = Make(L"STATIC", L"No vote cast yet", 0, 66, 554, 330, 22, 0, textFont);

    // ---------- Right panel: STEP 2 VERIFY RECEIPT ----------
    sectionLabels.push_back(Make(L"STATIC", L"STEP 2: VERIFY RECEIPT", 0, 470, 136, 400, 24, 0, sectionFont));
    sectionLabels.push_back(Make(L"STATIC", L"Voter ID", 0, 470, 170, 180, 20, 0, labelFont));
    verifyIdEdit = Make(L"EDIT", L"", inputStyle, 470, 192, 180, 30, ID_VERIFY_ID, textFont, WS_EX_CLIENTEDGE);
    SendMessageW(verifyIdEdit, EM_LIMITTEXT, 9, 0);
    sectionLabels.push_back(Make(L"STATIC", L"Receipt Code", 0, 665, 170, 180, 20, 0, labelFont));
    verifyCodeEdit = Make(L"EDIT", L"", inputStyle, 665, 192, 180, 30, ID_VERIFY_CODE, textFont, WS_EX_CLIENTEDGE);
    SendMessageW(verifyCodeEdit, EM_LIMITTEXT, 9, 0);
    Make(L"BUTTON", L"VERIFY", WS_TABSTOP | BS_OWNERDRAW, 860, 192, 130, 30, ID_VERIFY, buttonFont);

    // ---------- Right panel: STEP 3 / STEP 4 table ----------
    tableTitle = Make(L"STATIC", L"BALLOT BOX CHECK / ELECTION RESULTS", 0, 470, 238, 660, 22, 0, sectionFont);
    sectionLabels.push_back(tableTitle);
    table = Make(WC_LISTVIEWW, L"", WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_NOSORTHEADER,
                 470, 264, 660, 186, ID_TABLE, textFont, WS_EX_CLIENTEDGE);
    SendMessageW(table, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    SetTable(L"BALLOT BOX CHECK / ELECTION RESULTS", { { L"Item", 300 }, { L"Value", 340 } });

    statusLabel = Make(L"STATIC", L"", 0, 470, 456, 660, 22, 0, labelFont);
    details = Make(L"EDIT", L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL,
                   470, 482, 660, 104, ID_DETAILS, monoFont, WS_EX_CLIENTEDGE);

    // ---------- Bottom buttons ----------
    const wchar_t* names[] = { L"CAST VOTE", L"BALLOT BOX CHECK", L"RESULTS (ADMIN)", L"CLEAR FORM", L"EXIT" };
    const int ids[] = { ID_CAST_VOTE, ID_BOX_CHECK, ID_RESULTS, ID_CLEAR, ID_EXIT };
    const int buttonWidth = 190, gap = 38;
    for (int i = 0; i < 5; i++) {
        HWND button = Make(L"BUTTON", names[i], WS_TABSTOP | BS_OWNERDRAW,
                           gap + i * (buttonWidth + gap), 624, buttonWidth, 44, ids[i], buttonFont);
        if (ids[i] == ID_RESULTS)
            resultsButton = button;
    }

    HideBallot();

    // Same as main(): if closed.txt exists the voting step is skipped
    if (Backend::ElectionOpen())
        SetMessage(START_MESSAGE, Theme::Text);
    else
        SetMessage(L"The election is already closed. Voting step skipped.", Theme::Bad);
}

void MainWindow::Paint() {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(hwnd, &ps);

    RECT client;
    GetClientRect(hwnd, &client);
    Theme::Fill(dc, client, Theme::Page);

    // Header band
    RECT header = Scaled(HEADER);
    header.right = client.right;
    Theme::Fill(dc, header, Theme::Header);
    SetBkMode(dc, TRANSPARENT);

    RECT titleRect = { 0, S(14), client.right, S(62) };
    HGDIOBJ oldFont = SelectObject(dc, titleFont);
    SetTextColor(dc, Theme::HeaderText);
    DrawTextW(dc, L"ELECTRONIC VOTING SYSTEM", -1, &titleRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    RECT subRect = { 0, S(64), client.right, S(88) };
    SelectObject(dc, subtitleFont);
    SetTextColor(dc, Theme::HeaderSub);
    DrawTextW(dc, L"ONE PERSON, ONE VOTE   \x2022   SEALED BALLOT BOX   \x2022   RECEIPT VERIFICATION",
              -1, &subRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(dc, oldFont);

    // Panels
    RECT left = Scaled(LEFT_PANEL);
    RECT right = Scaled(RIGHT_PANEL);
    Theme::Fill(dc, left, Theme::Panel);
    Theme::Frame(dc, left, Theme::PanelBorder);
    Theme::Fill(dc, right, Theme::Panel);
    Theme::Frame(dc, right, Theme::PanelBorder);
    Theme::Fill(dc, Scaled(RECEIPT_BOX), Theme::Accent);

    EndPaint(hwnd, &ps);
}

LRESULT MainWindow::ColorStatic(HDC dc, HWND control) {
    if (control == receiptTitle || control == receiptCode || control == receiptVoter) {
        SetBkColor(dc, Theme::Accent);
        SetTextColor(dc, control == receiptVoter ? Theme::Text : Theme::Label);
        return (LRESULT)accentBrush;
    }
    if (control == details) {
        SetBkColor(dc, Theme::Details);
        SetTextColor(dc, Theme::Text);
        return (LRESULT)detailsBrush;
    }

    COLORREF color = Theme::Text;
    if (control == messageLabel)
        color = messageColor;
    else if (control == statusLabel)
        color = statusColor;
    else
        for (HWND label : sectionLabels)
            if (label == control)
                color = Theme::Label;

    SetBkColor(dc, Theme::Panel);
    SetTextColor(dc, color);
    return (LRESULT)panelBrush;
}

void MainWindow::OnCommand(int id, int code) {
    switch (id) {
    case IDOK: {
        // Enter key: run the action that belongs to the box being typed in
        HWND focus = GetFocus();
        if (focus == voterIdEdit)
            OnShowBallot();
        else if (focus == verifyIdEdit || focus == verifyCodeEdit)
            OnVerifyReceipt();
        break;
    }
    case ID_VOTER_ID:
        // A different Voter ID needs a new ballot
        if (code == EN_CHANGE && ballotOpen) {
            HideBallot();
            SetMessage(START_MESSAGE, Theme::Text);
        }
        break;
    case ID_SHOW_BALLOT:  OnShowBallot();     break;
    case ID_VERIFY:       OnVerifyReceipt();  break;
    case ID_CAST_VOTE:    OnCastVote();       break;
    case ID_BOX_CHECK:    OnBallotBoxCheck(); break;
    case ID_RESULTS:      OnResults();        break;
    case ID_CLEAR:        OnClearForm();      break;
    case ID_EXIT:         DestroyWindow(hwnd); break;
    }
}

// ---------------- STEP 1: CAST YOUR VOTE ----------------

void MainWindow::OnShowBallot() {
    std::string id = Text::Trim(Text::Narrow(GetText(voterIdEdit)));
    HideBallot();
    if (!Text::IsDigits(id)) {
        SetMessage(L"Please enter your Voter ID.", Theme::Bad);
        SetFocus(voterIdEdit);
        return;
    }

    Backend::Ballot ballot = Backend::ShowBallot(id);
    if (!ballot.open) {
        SetMessage(Text::ForWindow(ballot.message), Theme::Bad);
        return;
    }

    ballotOpen = true;
    ballotVoterId = id;
    ballotNames = ballot.names;
    SetMessage(Text::ForWindow(ballot.message), Theme::Good);

    int count = (int)ballotNames.size();
    if (count > MAX_CHOICES)
        count = MAX_CHOICES;
    int spacing = count > 0 ? 144 / count : 34;
    if (spacing > 34)
        spacing = 34;
    for (int i = 0; i < count; i++) {
        std::wstring label = std::to_wstring(i + 1) + L".  " + Text::Widen(ballotNames[i]);
        SetWindowTextW(choices[i], label.c_str());
        SendMessageW(choices[i], BM_SETCHECK, BST_UNCHECKED, 0);
        SetWindowPos(choices[i], nullptr, S(60), S(330 + i * spacing), S(340), S(28), SWP_NOZORDER);
        ShowWindow(choices[i], SW_SHOW);
    }
    ShowWindow(ballotLabel, SW_SHOW);
}

void MainWindow::OnCastVote() {
    if (!ballotOpen) {
        SetMessage(START_MESSAGE, Theme::Bad);
        SetFocus(voterIdEdit);
        return;
    }

    int choice = 0;
    for (int i = 0; i < MAX_CHOICES; i++)
        if (IsWindowVisible(choices[i]) && SendMessageW(choices[i], BM_GETCHECK, 0, 0) == BST_CHECKED)
            choice = i + 1;
    if (choice == 0) {
        SetMessage(L"Please select a candidate on the ballot.", Theme::Bad);
        return;
    }

    std::wstring question = L"You selected " + Text::Widen(ballotNames[choice - 1]) + L". Confirm?";
    if (MessageBoxW(hwnd, question.c_str(), L"Confirm Vote", MB_YESNO | MB_ICONQUESTION) != IDYES) {
        SetMessage(L"Vote cancelled.", Theme::Bad);
        return;
    }

    Backend::VoteResult vote = Backend::CastVote(ballotVoterId, choice);
    SetWindowTextW(voterIdEdit, L"");
    HideBallot();

    if (!vote.counted) {
        SetMessage(Text::ForWindow(vote.message), Theme::Bad);
        return;
    }

    SetWindowTextW(receiptCode, Text::Widen(vote.code).c_str());
    SetWindowTextW(receiptVoter, Text::Widen(vote.voter).c_str());
    SetDetails(vote.receipt);
    SetMessage(L"Status : Vote Counted\r\nKeep your receipt code to verify your vote.", Theme::Good);
    MessageBoxW(hwnd, Text::ForWindow(vote.receipt).c_str(), L"Vote Receipt", MB_OK | MB_ICONINFORMATION);
    if (!ExcelExport::AddVote(vote)) {
        std::wstring warning = std::wstring(L"The vote is counted, but it could not be added to ") +
                               ExcelExport::VOTE_LOG_FILE + L".\r\nClose the file in Excel and try again.";
        MessageBoxW(hwnd, warning.c_str(), L"Excel Sheet", MB_OK | MB_ICONWARNING);
    }
    SetFocus(voterIdEdit);
}

// ---------------- STEP 2: VERIFY RECEIPT ----------------

void MainWindow::OnVerifyReceipt() {
    std::string id = Text::Trim(Text::Narrow(GetText(verifyIdEdit)));
    std::string code = Text::Trim(Text::Narrow(GetText(verifyCodeEdit)));
    if (!Text::IsDigits(id) || !Text::IsDigits(code)) {
        MessageBoxW(hwnd, L"Please enter your Voter ID and Receipt Code (numbers).", L"Verify Receipt",
                    MB_OK | MB_ICONWARNING);
        return;
    }

    std::string answer = Backend::VerifyReceipt(id, code);
    bool valid = Text::StartsWith(answer, "Valid receipt");
    SetDetails("========== STEP 2: VERIFY RECEIPT ==========\nVoter ID: " + id +
               "\nReceipt Code: " + code + "\n\n" + answer);
    MessageBoxW(hwnd, Text::ForWindow(answer).c_str(), L"Verify Receipt",
                MB_OK | (valid ? MB_ICONINFORMATION : MB_ICONWARNING));
}

// ---------------- STEP 3: BALLOT BOX CHECK ----------------

void MainWindow::OnBallotBoxCheck() {
    Backend::BoxCheck check = Backend::BallotBoxCheck();

    SetTable(L"STEP 3: BALLOT BOX CHECK", { { L"Check", 300 }, { L"Value", 340 } });
    for (const Backend::Row& row : check.rows)
        AddTableRow({ Text::Widen(row.cells[0]), Text::Widen(row.cells[1]) });

    std::string firstLine = Text::Lines(check.result).empty() ? "" : Text::Lines(check.result)[0];
    SetStatus(Text::Widen(firstLine), check.safe ? Theme::Good : Theme::Bad);
    SetDetails(check.output);

    if (check.safe)
        return;

    // Same as main(): tamper report only with the Admin PIN
    std::wstring pin;
    bool asked = AskAdminPin(hwnd, L"Tamper Report",
                             L"Tampering found! Enter Admin PIN to see the tamper report:", pin);
    if (asked && Backend::IsAdminPin(Text::Narrow(pin))) {
        std::string report = Backend::TamperReport();
        SetDetails(check.output + "\n\n" + report);
        MessageBoxW(hwnd, Text::ForWindow(report).c_str(), L"Tamper Report", MB_OK | MB_ICONWARNING);
    }
    else {
        SetDetails(check.output + "\n\nTamper report not shown.");
        if (asked)
            MessageBoxW(hwnd, L"Wrong PIN! Tamper report not shown.", L"Tamper Report", MB_OK | MB_ICONERROR);
    }
}

// ---------------- STEP 4: ELECTION RESULTS ----------------

void MainWindow::OnResults() {
    if (resultsLocked) {
        MessageBoxW(hwnd, L"Too many wrong attempts. Results are locked.", L"Election Results", MB_OK | MB_ICONERROR);
        return;
    }

    std::wstring prompt = L"Enter Admin PIN to close the election and show the results:";
    while (true) {
        std::wstring pin;
        if (!AskAdminPin(hwnd, L"Election Results (Admin)", prompt, pin))
            return;
        if (Backend::IsAdminPin(Text::Narrow(pin)))
            break;
        wrongPinTries++;
        if (wrongPinTries >= 3) {
            resultsLocked = true;
            EnableWindow(resultsButton, FALSE);
            MessageBoxW(hwnd, L"Too many wrong attempts. Results are locked.", L"Election Results",
                        MB_OK | MB_ICONERROR);
            return;
        }
        prompt = L"Wrong PIN! Enter Admin PIN:";
    }

    Backend::Results results = Backend::CloseElectionAndShowResults();

    SetTable(L"STEP 4: ELECTION RESULTS",
             { { L"Candidate", 210 }, { L"Votes", 80 }, { L"Percentage", 100 }, { L"Bar Chart", 250 } });
    for (const Backend::Row& row : results.rows) {
        std::wstring bar(row.cells[3].size(), L'\x2588');
        AddTableRow({ Text::Widen(row.cells[0]), Text::Widen(row.cells[1]), Text::Widen(row.cells[2]), bar });
    }

    SetStatus(Text::Widen(results.headline), Theme::Good);
    SetDetails(results.output);
    HideBallot();
    SetMessage(L"Voting is closed.", Theme::Bad);
    std::wstring summary = Text::ForWindow(results.summary);
    if (ExcelExport::SaveResults(results))
        summary += std::wstring(L"\r\n\r\nSaved to ") + ExcelExport::RESULTS_FILE;
    else
        summary += std::wstring(L"\r\n\r\nCould not save ") + ExcelExport::RESULTS_FILE +
                   L" (close it in Excel and show the results again).";
    MessageBoxW(hwnd, summary.c_str(), L"Election Results", MB_OK | MB_ICONINFORMATION);
}

// ---------------- CLEAR FORM ----------------

void MainWindow::OnClearForm() {
    SetWindowTextW(voterIdEdit, L"");
    SetWindowTextW(verifyIdEdit, L"");
    SetWindowTextW(verifyCodeEdit, L"");
    HideBallot();
    SetWindowTextW(receiptCode, L"-----");
    SetWindowTextW(receiptVoter, L"No vote cast yet");
    SetTable(L"BALLOT BOX CHECK / ELECTION RESULTS", { { L"Item", 300 }, { L"Value", 340 } });
    SetStatus(L"", Theme::Text);
    SetDetails("");
    if (Backend::ElectionOpen())
        SetMessage(START_MESSAGE, Theme::Text);
    else
        SetMessage(L"Voting is closed.", Theme::Bad);
    SetFocus(voterIdEdit);
}

// ---------------- Helpers ----------------

void MainWindow::HideBallot() {
    ballotOpen = false;
    ballotVoterId.clear();
    ballotNames.clear();
    for (int i = 0; i < MAX_CHOICES; i++) {
        SendMessageW(choices[i], BM_SETCHECK, BST_UNCHECKED, 0);
        ShowWindow(choices[i], SW_HIDE);
    }
    ShowWindow(ballotLabel, SW_HIDE);
}

void MainWindow::SetMessage(const std::wstring& text, COLORREF color) {
    messageColor = color;
    SetWindowTextW(messageLabel, text.c_str());
    InvalidateRect(messageLabel, nullptr, TRUE);
}

void MainWindow::SetStatus(const std::wstring& text, COLORREF color) {
    statusColor = color;
    SetWindowTextW(statusLabel, text.c_str());
    InvalidateRect(statusLabel, nullptr, TRUE);
}

void MainWindow::SetDetails(const std::string& text) {
    SetWindowTextW(details, Text::ForWindow(text).c_str());
}

void MainWindow::SetTable(const std::wstring& title, const std::vector<std::pair<std::wstring, int>>& columns) {
    SetWindowTextW(tableTitle, title.c_str());
    SendMessageW(table, LVM_DELETEALLITEMS, 0, 0);
    while (SendMessageW(table, LVM_DELETECOLUMN, 0, 0)) {
    }
    for (size_t i = 0; i < columns.size(); i++) {
        LVCOLUMNW column = {};
        column.mask = LVCF_TEXT | LVCF_WIDTH;
        column.pszText = (LPWSTR)columns[i].first.c_str();
        column.cx = S(columns[i].second);
        SendMessageW(table, LVM_INSERTCOLUMNW, (WPARAM)i, (LPARAM)&column);
    }
}

void MainWindow::AddTableRow(const std::vector<std::wstring>& cells) {
    LVITEMW item = {};
    item.mask = LVIF_TEXT;
    item.iItem = (int)SendMessageW(table, LVM_GETITEMCOUNT, 0, 0);
    item.pszText = (LPWSTR)cells[0].c_str();
    int row = (int)SendMessageW(table, LVM_INSERTITEMW, 0, (LPARAM)&item);
    for (size_t i = 1; i < cells.size(); i++) {
        LVITEMW cell = {};
        cell.iSubItem = (int)i;
        cell.pszText = (LPWSTR)cells[i].c_str();
        SendMessageW(table, LVM_SETITEMTEXTW, (WPARAM)row, (LPARAM)&cell);
    }
}

std::wstring MainWindow::GetText(HWND control) const {
    int length = GetWindowTextLengthW(control);
    std::vector<wchar_t> buffer(length + 1);
    GetWindowTextW(control, buffer.data(), length + 1);
    return buffer.data();
}
