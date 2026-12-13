// Windows front end (plain Win32, no extra libraries).
#include <windows.h>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>
#include "election.h"
using namespace std;

enum {
    ID_PRIMARY = IDOK,   // Enter key presses this button
    ID_SECONDARY = 100,
    ID_EDIT1,
    ID_EDIT2,
    ID_RADIO            // ID_RADIO .. ID_RADIO + TOTAL - 1
};

enum Screen {
    SC_CLOSED, SC_ID, SC_BALLOT, SC_RECEIPT, SC_VERIFY, SC_AUDIT,
    SC_REPORT, SC_PIN, SC_RESULTS, SC_LOCKED
};

const int WIDTH = 900, HEIGHT = 620, SIDE = 220, LEFT = 260, CONTENT = 590;

static HWND mainWnd;
static HFONT fontNormal, fontBold, fontTitle, fontMono;
static vector<HWND> controls;
static Screen screen;
static int current = -1;      // voter who is casting a ballot
static int order[TOTAL];      // random ballot order
static Receipt receipt;
static int pinTries = 0;
static bool revoting = false; // voting again after a tamper report
static int damagedCount = 0;

// ---------------- small helpers ----------------

static HWND add(const char* cls, const string& text, DWORD style, int x, int y, int w, int h,
                int id = 0, HFONT font = NULL, DWORD ex = 0) {
    HWND c = CreateWindowExA(ex, cls, text.c_str(), WS_CHILD | WS_VISIBLE | style,
                             x, y, w, h, mainWnd, (HMENU)(INT_PTR)id, NULL, NULL);
    SendMessageA(c, WM_SETFONT, (WPARAM)(font ? font : fontNormal), TRUE);
    controls.push_back(c);
    return c;
}

static void label(const string& text, int y, int h = 26, HFONT font = NULL) {
    add("STATIC", text, SS_NOPREFIX, LEFT, y, CONTENT, h, 0, font);
}

static HWND edit(int id, int y, DWORD extra = 0) {
    HWND e = add("EDIT", "", WS_TABSTOP | ES_AUTOHSCROLL | extra, LEFT, y, 240, 30, id, NULL, WS_EX_CLIENTEDGE);
    SendMessageA(e, EM_SETLIMITTEXT, 12, 0);
    return e;
}

static void primary(const string& text) {
    add("BUTTON", text, WS_TABSTOP | BS_DEFPUSHBUTTON, LEFT, 510, 220, 40, ID_PRIMARY, fontBold);
}

static void secondary(const string& text) {
    add("BUTTON", text, WS_TABSTOP | BS_PUSHBUTTON, LEFT + 236, 510, 220, 40, ID_SECONDARY);
}

static string textOf(int id) {
    char buf[64] = "";
    GetDlgItemTextA(mainWnd, id, buf, sizeof(buf));
    string s = buf;
    size_t a = s.find_first_not_of(" \t");
    size_t b = s.find_last_not_of(" \t");
    return a == string::npos ? "" : s.substr(a, b - a + 1);
}

static bool numberFrom(int id, int& out) {
    string s = textOf(id);
    if (s.empty() || s.find_first_not_of("0123456789") != string::npos || s.size() > 9)
        return false;
    out = atoi(s.c_str());
    return true;
}

static void message(const string& text, UINT icon = MB_ICONINFORMATION) {
    MessageBoxA(mainWnd, text.c_str(), "Electronic Voting System", MB_OK | icon);
}

static bool ask(const string& text) {
    return MessageBoxA(mainWnd, text.c_str(), "Electronic Voting System",
                       MB_YESNO | MB_ICONQUESTION) == IDYES;
}

static int stepOf(Screen s) {
    switch (s) {
    case SC_CLOSED: case SC_ID: case SC_BALLOT: case SC_RECEIPT: return 1;
    case SC_VERIFY: return 2;
    case SC_AUDIT: case SC_REPORT: return 3;
    default: return 4;
    }
}

// ---------------- screens ----------------

static void show(Screen s) {
    for (size_t i = 0; i < controls.size(); i++)
        DestroyWindow(controls[i]);
    controls.clear();
    screen = s;
    HWND focus = NULL;

    if (s == SC_CLOSED) {
        label("Step 1: Cast Your Vote", 30, 44, fontTitle);
        label("The election is already closed. Voting step skipped.", 100);
        primary("Continue");
    }
    else if (s == SC_ID) {
        label("Step 1: Cast Your Vote", 30, 44, fontTitle);
        label("Enter your Voter ID:", 110);
        focus = edit(ID_EDIT1, 140);
        primary("Continue");
        secondary("Finish voting");
    }
    else if (s == SC_BALLOT) {
        label("Ballot Paper", 30, 44, fontTitle);
        label("Welcome, " + voters[current].name + "!", 90, 26, fontBold);
        label("Names appear in random order. Select one candidate.", 120);
        for (int i = 0; i < TOTAL; i++) {
            DWORD style = BS_AUTORADIOBUTTON | (i == 0 ? WS_GROUP | WS_TABSTOP : 0);
            // no radio gets the focus: focusing one would also select it
            add("BUTTON", to_string(i + 1) + ".  " + candidates[order[i]].name, style,
                LEFT, 170 + i * 55, 420, 40, ID_RADIO + i, fontBold);
        }
        primary("Cast vote");
        secondary("Cancel");
    }
    else if (s == SC_RECEIPT) {
        label("Vote Receipt", 30, 44, fontTitle);
        string r = "************ VOTE RECEIPT ************\r\n\r\n"
                   "Voter  : " + voters[current].name + " (ID " + voters[current].id + ")\r\n"
                   "Receipt: " + to_string(receipt.code) + "\r\n"
                   "Time   : " + receipt.time + "\r\n"
                   "Seal   : " + to_string(receipt.seal) + "\r\n"
                   "Status : Vote Counted\r\n\r\n"
                   "(Stored with a voter code, not your name)";
        add("EDIT", r, ES_MULTILINE | ES_READONLY, LEFT, 100, 480, 250, 0, fontMono, WS_EX_CLIENTEDGE);
        label("Note your receipt code. You need it in Step 2.", 370);
        label("Does another voter want to cast a vote?", 470, 26, fontBold);
        primary("Yes, next voter");
        secondary("No, finish voting");
    }
    else if (s == SC_VERIFY) {
        label("Step 2: Verify Receipt", 30, 44, fontTitle);
        label("Optional. Any voter can check that their vote is counted.", 90);
        label("Voter ID:", 140);
        focus = edit(ID_EDIT1, 170);
        label("Receipt Code:", 220);
        edit(ID_EDIT2, 250, ES_NUMBER);
        primary("Verify");
        secondary("Go to ballot box check");
    }
    else if (s == SC_AUDIT) {
        Audit a = auditBox();
        label("Step 3: Ballot Box Check", 30, 44, fontTitle);
        string t = "Ballots in box    : " + to_string(a.ballots) + "\r\n"
                   "Voter log entries : " + to_string(a.logEntries) + "\r\n"
                   "Damaged ballots   : " + to_string(a.damaged) + "\r\n"
                   "Missing ballots   : " + to_string(a.missing) + "\r\n"
                   "Valid ballots     : " + to_string(a.ballots - a.damaged);
        if (a.ballots > 0)
            t += "\r\nLatest seal       : " + to_string(a.latestSeal);
        add("EDIT", t, ES_MULTILINE | ES_READONLY, LEFT, 100, 480, 160, 0, fontMono, WS_EX_CLIENTEDGE);
        if (a.safe) {
            label("RESULT: Ballot box is SAFE. No tampering found.", 290, 30, fontBold);
            primary("Continue to results");
        }
        else {
            label("RESULT: TAMPERING DETECTED!", 290, 30, fontBold);
            label("Damaged ballots are put in quarantine and are NOT counted.", 325);
            label("Voting and results continue with the valid ballots.", 352);
            if (revoting) {
                primary("Continue to results");
            }
            else {
                label("Enter Admin PIN to see the tamper report:", 410);
                focus = edit(ID_EDIT1, 440, ES_PASSWORD | ES_NUMBER);
                primary("Show tamper report");
                secondary("Skip");
            }
        }
    }
    else if (s == SC_REPORT) {
        label("Tamper Report", 30, 44, fontTitle);
        vector<string> lines = tamperReport();
        string t;
        for (size_t i = 0; i < lines.size(); i++)
            t += lines[i] + "\r\n";
        add("EDIT", t, ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL,
            LEFT, 90, 610, 390, 0, fontMono, WS_EX_CLIENTEDGE);
        if (electionOpen) {
            primary("Let them vote again");
            secondary("Continue to results");
        }
        else {
            primary("Continue to results");
        }
    }
    else if (s == SC_PIN) {
        label("Step 4: Election Results", 30, 44, fontTitle);
        label("Admin only. This closes the election permanently.", 90);
        label("Enter Admin PIN:", 140);
        focus = edit(ID_EDIT1, 170, ES_PASSWORD | ES_NUMBER);
        primary("Close election");
    }
    else if (s == SC_RESULTS) {
        label("Step 4: Election Results", 30, 44, fontTitle);
        int total = 0, highest = 0;
        for (int i = 0; i < TOTAL; i++) {
            total += candidates[i].votes;
            if (candidates[i].votes > highest)
                highest = candidates[i].votes;
        }
        if (total == 0) {
            label("No valid votes were counted.", 110, 26, fontBold);
            if (damagedCount > 0)
                label("Damaged ballots excluded: " + to_string(damagedCount), 140);
        }
        else {
            // names and figures here; the bars are drawn in WM_PAINT
            string winners;
            int count = 0;
            for (int i = 0; i < TOTAL; i++) {
                int y = 100 + i * 55;
                add("STATIC", candidates[i].name, 0, LEFT, y + 4, 150, 26, 0, fontBold);
                add("STATIC", to_string(candidates[i].votes) + " (" + to_string(candidates[i].votes * 100 / total) + "%)",
                    0, LEFT + 500, y + 4, 110, 26);
                if (candidates[i].votes == highest) {
                    winners += (count ? ", " : "") + candidates[i].name;
                    count++;
                }
            }
            label("Valid votes counted: " + to_string(total) + " out of " + to_string(VOTERS) + " registered voters", 340);
            if (damagedCount > 0)
                label("Damaged ballots excluded: " + to_string(damagedCount) + " (see Step 3 tamper report)", 370);
            label(count > 1 ? "Result: TIE between:" : "WINNER:", 410, 30, fontBold);
            label(winners, 440, 60, count > 1 ? fontBold : fontTitle);
        }
        primary("Exit");
    }
    else if (s == SC_LOCKED) {
        label("Step 4: Election Results", 30, 44, fontTitle);
        label("Too many wrong attempts. Results are locked.", 110, 30, fontBold);
        primary("Exit");
    }

    if (!focus)
        focus = GetDlgItem(mainWnd, ID_PRIMARY);
    SetFocus(focus);
    InvalidateRect(mainWnd, NULL, TRUE);
}

// ---------------- button actions ----------------

// After voting ends: step 2 the first time, step 3 again after a re-vote.
static void finishVoting() {
    show(revoting ? SC_AUDIT : SC_VERIFY);
}

static void onPrimary() {
    if (screen == SC_CLOSED) {
        show(SC_VERIFY);
    }
    else if (screen == SC_ID) {
        string id = textOf(ID_EDIT1);
        if (id.empty()) {
            message("Please enter your Voter ID.", MB_ICONWARNING);
            return;
        }
        VoterStatus status = checkVoter(id);
        if (status == NOT_REGISTERED) {
            message("Access denied. This ID is not in the voter list.", MB_ICONERROR);
        }
        else if (status == ALREADY_VOTED) {
            message(voters[findVoter(id)].name + ", you have already voted. One person, one vote!", MB_ICONWARNING);
        }
        else {
            if (status == MAY_VOTE_AGAIN)
                message("Your earlier ballot is damaged or missing and is NOT counted.\nYou are allowed to vote again.");
            current = findVoter(id);
            mixOrder(order);
            show(SC_BALLOT);
        }
    }
    else if (screen == SC_BALLOT) {
        int choice = -1;
        for (int i = 0; i < TOTAL; i++)
            if (IsDlgButtonChecked(mainWnd, ID_RADIO + i) == BST_CHECKED)
                choice = i;
        if (choice == -1) {
            message("Please select a candidate. Your vote has NOT been counted yet.", MB_ICONWARNING);
            return;
        }
        if (!ask("You selected " + candidates[order[choice]].name + ". Confirm?")) {
            message("Vote cancelled.");
            show(SC_ID);
            return;
        }
        if (!castVote(current, order[choice], receipt)) {
            message("Could not save the vote. Check that the data folder is writable.", MB_ICONERROR);
            return;
        }
        show(SC_RECEIPT);
    }
    else if (screen == SC_RECEIPT) {
        show(SC_ID);
    }
    else if (screen == SC_VERIFY) {
        string id = textOf(ID_EDIT1);
        int code;
        if (id.empty() || !numberFrom(ID_EDIT2, code)) {
            message("Please enter your Voter ID and receipt code.", MB_ICONWARNING);
            return;
        }
        ReceiptStatus status = verifyReceipt(id, code);
        if (status == RECEIPT_VALID)
            message("Valid receipt. Your vote is counted.");
        else if (status == RECEIPT_NOT_COUNTED)
            message("Your ballot was damaged or is missing and is NOT counted. Please vote again.", MB_ICONWARNING);
        else
            message("No vote found with this ID and code.", MB_ICONERROR);
        show(SC_VERIFY);
    }
    else if (screen == SC_AUDIT) {
        if (auditBox().safe || revoting) {
            show(SC_PIN);
            return;
        }
        int pin;
        if (numberFrom(ID_EDIT1, pin) && pin == 1234) {
            show(SC_REPORT);
        }
        else {
            message("Tamper report not shown.", MB_ICONWARNING);
            show(SC_PIN);
        }
    }
    else if (screen == SC_REPORT) {
        if (electionOpen) {
            revoting = true;
            show(SC_ID);
        }
        else {
            show(SC_PIN);
        }
    }
    else if (screen == SC_PIN) {
        int pin;
        if (!numberFrom(ID_EDIT1, pin)) {
            message("Please enter a number.", MB_ICONWARNING);
            return;
        }
        if (pin == 1234) {
            closeElection();
            damagedCount = recount();
            show(SC_RESULTS);
        }
        else if (++pinTries >= 3) {
            show(SC_LOCKED);
        }
        else {
            message("Wrong PIN!", MB_ICONERROR);
            show(SC_PIN);
        }
    }
    else {
        DestroyWindow(mainWnd);
    }
}

static void onSecondary() {
    if (screen == SC_ID || screen == SC_RECEIPT) {
        finishVoting();
    }
    else if (screen == SC_BALLOT) {
        message("Vote cancelled.");
        show(SC_ID);
    }
    else if (screen == SC_VERIFY) {
        show(SC_AUDIT);
    }
    else if (screen == SC_AUDIT || screen == SC_REPORT) {
        show(SC_PIN);
    }
}

// ---------------- painting ----------------

static void fill(HDC dc, int x, int y, int w, int h, COLORREF color) {
    RECT r = { x, y, x + w, y + h };
    HBRUSH b = CreateSolidBrush(color);
    FillRect(dc, &r, b);
    DeleteObject(b);
}

static void paint(HDC dc) {
    fill(dc, 0, 0, SIDE, HEIGHT, RGB(20, 54, 66));
    SetBkMode(dc, TRANSPARENT);
    SelectObject(dc, fontBold);
    SetTextColor(dc, RGB(255, 255, 255));
    TextOutA(dc, 22, 30, "ELECTRONIC", 10);
    TextOutA(dc, 22, 52, "VOTING SYSTEM", 13);

    const char* steps[4] = { "1.  Cast vote", "2.  Verify receipt", "3.  Ballot box check", "4.  Results" };
    for (int i = 0; i < 4; i++) {
        int y = 110 + i * 48;
        bool active = stepOf(screen) == i + 1;
        if (active)
            fill(dc, 0, y - 8, SIDE, 38, RGB(38, 110, 120));
        SelectObject(dc, active ? fontBold : fontNormal);
        SetTextColor(dc, active ? RGB(255, 255, 255) : RGB(160, 190, 196));
        TextOutA(dc, 22, y, steps[i], (int)strlen(steps[i]));
    }

    if (screen == SC_RESULTS) {
        int total = 0;
        for (int i = 0; i < TOTAL; i++)
            total += candidates[i].votes;
        for (int i = 0; total > 0 && i < TOTAL; i++) {
            int y = 100 + i * 55;
            fill(dc, LEFT + 160, y, 320, 30, RGB(225, 232, 234));
            fill(dc, LEFT + 160, y, 320 * candidates[i].votes / total, 30, RGB(38, 110, 120));
        }
    }
}

static LRESULT CALLBACK WndProc(HWND wnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_COMMAND:
        if (HIWORD(wp) == BN_CLICKED) {
            if (LOWORD(wp) == ID_PRIMARY && GetDlgItem(wnd, ID_PRIMARY))
                onPrimary();
            else if (LOWORD(wp) == ID_SECONDARY)
                onSecondary();
        }
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(wnd, &ps);
        paint(dc);
        EndPaint(wnd, &ps);
        return 0;
    }
    case WM_CTLCOLORSTATIC:
        SetBkColor((HDC)wp, RGB(255, 255, 255));
        return (LRESULT)GetStockObject(WHITE_BRUSH);
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(wnd, msg, wp, lp);
}

static HFONT makeFont(int height, int weight, const char* face) {
    return CreateFontA(height, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, face);
}

// Keep votes.txt and the other files next to the program.
static void useProgramFolder() {
    char path[MAX_PATH];
    DWORD n = GetModuleFileNameA(NULL, path, MAX_PATH);
    if (n == 0 || n >= MAX_PATH)
        return;
    string p = path;
    SetCurrentDirectoryA(p.substr(0, p.find_last_of("\\/")).c_str());
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCmd) {
    useProgramFolder();
    srand((unsigned int)time(0));
    loadData();

    fontNormal = makeFont(-17, FW_NORMAL, "Segoe UI");
    fontBold = makeFont(-18, FW_SEMIBOLD, "Segoe UI");
    fontTitle = makeFont(-30, FW_SEMIBOLD, "Segoe UI");
    fontMono = makeFont(-16, FW_NORMAL, "Consolas");

    WNDCLASSA wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    wc.lpszClassName = "VotingSystem";
    RegisterClassA(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT r = { 0, 0, WIDTH, HEIGHT };
    AdjustWindowRect(&r, style, FALSE);
    mainWnd = CreateWindowA("VotingSystem", "Electronic Voting System", style, CW_USEDEFAULT, CW_USEDEFAULT,
                            r.right - r.left, r.bottom - r.top, NULL, NULL, instance, NULL);
    ShowWindow(mainWnd, showCmd);
    show(electionOpen ? SC_ID : SC_CLOSED);

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageA(mainWnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    return (int)msg.wParam;
}
