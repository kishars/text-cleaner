// 文本清理工具 - 现代 UI (Win32 自绘)
// copyright@kishars 2026-2030

#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <string>
#include <regex>
#include <sstream>
#include <vector>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "msimg32.lib")

// ---------- IDs ----------
#define IDC_INPUT        1001
#define IDC_OUTPUT       1002
#define IDC_BTN_PROCESS  1003
#define IDC_BTN_COPY     1004
#define IDC_BTN_CLEAR    1005
#define IDC_CHK_NEWLINE  1006
#define IDC_CHK_INDENT   1007
#define IDC_CHK_MD       1008
#define IDC_CHK_SPACES   1009
#define IDC_CHK_PARA     1010
#define IDC_BTN_SETTINGS 1020
#define IDC_FONT_SLIDER  1021
#define IDC_LBL_COPYRIGHT 1022

// ---------- Colors ----------
#define C_BG_TOP      RGB(222, 230, 245)
#define C_BG_BOT      RGB(235, 240, 250)
#define C_CARD        RGB(255, 255, 255)
#define C_BORDER      RGB(229, 231, 235)
#define C_BORDER_LT   RGB(232, 235, 244)
#define C_PRIMARY     RGB(79, 70, 229)
#define C_PRIMARY_HV  RGB(67, 56, 202)
#define C_HEAD_TOP    RGB(247, 245, 255)
#define C_HEAD_BOT    RGB(232, 226, 252)
#define C_TEXT        RGB(31, 41, 55)
#define C_SUBTEXT     RGB(107, 114, 128)
#define C_MUTED       RGB(156, 163, 175)
#define C_WHITE       RGB(255, 255, 255)
#define C_BTN_PRESS   RGB(245, 246, 250)
#define C_CHK_BORDER  RGB(209, 213, 219)

// ---------- Globals ----------
HINSTANCE g_hInst;
HWND g_hWnd;
HWND hInput, hOutput;
HWND hChkNewline, hChkIndent, hChkMD, hChkSpaces, hChkPara;
HWND hBtnProcess, hBtnCopy, hBtnClear, hBtnSettings;
HWND hFontSlider;
HFONT hFontTitle, hFontSubtitle, hFontUI, hFontUIB, hFontMono, hFontMD, hFontSym, hFontSymBig, hFontCount;
HBRUSH hBrushWhite;

int  g_inCount = 0, g_outCount = 0;
bool g_ready = false;
bool g_sliderVisible = false;
int  g_fontScale = 100;   // percent; affects everything except title
bool g_chkState[5] = { true, true, true, true, false };  // newline/indent/md/spaces/para
WNDPROC g_oldEditProc;

// Layout
RECT rcCard, rcTitleIcon, rcTitleText, rcSubText, rcSettings;
RECT rcOpt, rcInCard, rcOutCard, rcInHead, rcOutHead, rcInBody, rcOutBody;
RECT rcInCount, rcOutCount, rcBtnP, rcBtnC, rcBtnX, rcChk[5];

const wchar_t* CHK_LABELS[5] = {
    L"去除换行", L"去除缩进", L"去除 Markdown 格式",
    L"合并多余空格", L"保留段落间距（双换行）"
};

// ---------- helpers ----------
static void FillRound(HDC hdc, RECT rc, int r, COLORREF fill, COLORREF border) {
    HBRUSH hBr = CreateSolidBrush(fill);
    HPEN hPen = CreatePen(PS_SOLID, 1, border ? border : fill);
    HBRUSH oldBr = (HBRUSH)SelectObject(hdc, hBr);
    HPEN oldPen = (HPEN)SelectObject(hdc, hPen);
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, r, r);
    SelectObject(hdc, oldBr); SelectObject(hdc, oldPen);
    DeleteObject(hBr); DeleteObject(hPen);
}

static void GradVert(HDC hdc, RECT rc, COLORREF top, COLORREF bot) {
    TRIVERTEX v[2];
    v[0].x = rc.left;  v[0].y = rc.top;
    v[0].Red = (COLOR16)(GetRValue(top) << 8);
    v[0].Green = (COLOR16)(GetGValue(top) << 8);
    v[0].Blue = (COLOR16)(GetBValue(top) << 8);
    v[0].Alpha = 0;
    v[1].x = rc.right; v[1].y = rc.bottom;
    v[1].Red = (COLOR16)(GetRValue(bot) << 8);
    v[1].Green = (COLOR16)(GetGValue(bot) << 8);
    v[1].Blue = (COLOR16)(GetBValue(bot) << 8);
    v[1].Alpha = 0;
    GRADIENT_RECT gr = {0, 1};
    GradientFill(hdc, v, 2, &gr, 1, GRADIENT_FILL_RECT_V);
}

static void DrawTxt(HDC hdc, LPCWSTR s, RECT rc, HFONT f, COLORREF c, UINT fmt) {
    HFONT old = (HFONT)SelectObject(hdc, f);
    SetTextColor(hdc, c);
    SetBkMode(hdc, TRANSPARENT);
    DrawText(hdc, s, -1, &rc, fmt);
    SelectObject(hdc, old);
}

// ---------- regex / processText ----------
std::wstring rxr(const std::wstring& t, const std::wstring& p, const std::wstring& r,
                 std::regex_constants::syntax_option_type f = std::regex_constants::ECMAScript) {
    try { return std::regex_replace(t, std::wregex(p, f), r); } catch(...) { return t; }
}

std::wstring processText(const std::wstring& input) {
    std::wstring text = input;
    bool rmNL = g_chkState[0];
    bool rmIn = g_chkState[1];
    bool rmMD = g_chkState[2];
    bool rmSP = g_chkState[3];
    bool kpP  = g_chkState[4];
    if (rmMD) {
        text = rxr(text, L"```[\\s\\S]*?```", L" ");
        text = rxr(text, L"`([^`]+)`", L"$1");
        text = rxr(text, L"(?m)^#{1,6}\\s+", L"");
        text = rxr(text, L"\\*\\*\\*(.+?)\\*\\*\\*", L"$1");
        text = rxr(text, L"___(.+?)___", L"$1");
        text = rxr(text, L"\\*\\*(.+?)\\*\\*", L"$1");
        text = rxr(text, L"__(.+?)__", L"$1");
        text = rxr(text, L"\\*(.+?)\\*", L"$1");
        text = rxr(text, L"_(.+?)_", L"$1");
        text = rxr(text, L"~~(.+?)~~", L"$1");
        text = rxr(text, L"!\\[([^\\]]*)\\]\\([^)]*\\)", L"$1");
        text = rxr(text, L"\\[([^\\]]+)\\]\\([^)]*\\)", L"$1");
        text = rxr(text, L"(?m)^>\\s*", L"");
        text = rxr(text, L"(?m)^[\\s]*[-*+]\\s+", L"");
        text = rxr(text, L"(?m)^[\\s]*\\d+\\.\\s+", L"");
        text = rxr(text, L"(?m)^[-*_]{3,}\\s*$", L"");
        text = rxr(text, L"(?m)^\\|?[\\s\\-:|]+\\|[\\s\\-:|]*\\|?\\s*$", L"");
        text = rxr(text, L"\\|", L" ");
        text = rxr(text, L"<[^>]+>", L"");
    }
    if (rmIn) text = rxr(text, L"(?m)^[ \\t]+", L"");
    if (rmNL) {
        if (kpP) {
            text = rxr(text, L"\\r\\n", L"\n");
            text = rxr(text, L"\\n{2,}", L"\x01PARA\x01");
            text = rxr(text, L"\\n", L" ");
            text = rxr(text, L"\x01PARA\x01", L"\n");
        } else text = rxr(text, L"\\r\\n|\\r|\\n", L" ");
    }
    if (rmSP) {
        if (kpP && rmNL) {
            std::wstring out; std::wistringstream ss(text); std::wstring line; bool first = true;
            while (std::getline(ss, line)) {
                line = rxr(line, L"\\s{2,}", L" ");
                size_t s = line.find_first_not_of(L" \t");
                size_t e = line.find_last_not_of(L" \t");
                line = (s != std::wstring::npos) ? line.substr(s, e - s + 1) : L"";
                if (!first) out += L"\n";
                out += line; first = false;
            }
            text = out;
        } else {
            text = rxr(text, L"\\s{2,}", L" ");
            size_t s = text.find_first_not_of(L" \t\r\n");
            size_t e = text.find_last_not_of(L" \t\r\n");
            text = (s != std::wstring::npos) ? text.substr(s, e - s + 1) : L"";
        }
    }
    return text;
}

void doProcess() {
    int len = GetWindowTextLength(hInput);
    std::wstring input(len + 1, L'\0');
    GetWindowText(hInput, &input[0], len + 1);
    input.resize(len);
    std::wstring result = processText(input);
    SetWindowText(hOutput, result.c_str());
    g_inCount = (int)input.size();
    g_outCount = (int)result.size();
    InvalidateRect(g_hWnd, NULL, FALSE);
}

void doCopy() {
    int len = GetWindowTextLength(hOutput);
    if (len == 0) return;
    std::wstring text(len + 1, L'\0');
    GetWindowText(hOutput, &text[0], len + 1);
    text.resize(len);
    if (OpenClipboard(g_hWnd)) {
        EmptyClipboard();
        HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, (text.size() + 1) * sizeof(wchar_t));
        if (hMem) {
            wchar_t* p = (wchar_t*)GlobalLock(hMem);
            wcscpy_s(p, text.size() + 1, text.c_str());
            GlobalUnlock(hMem);
            SetClipboardData(CF_UNICODETEXT, hMem);
        }
        CloseClipboard();
        SetWindowText(hBtnCopy, L"已复制");
        SetTimer(g_hWnd, 1, 1500, NULL);
    }
}

void doClear() {
    SetWindowText(hInput, L"");
    SetWindowText(hOutput, L"");
    g_inCount = 0; g_outCount = 0;
    InvalidateRect(g_hWnd, NULL, FALSE);
}

// ---------- Layout ----------
static void Layout(int w, int h) {
    if (!g_ready) return;
    int pad = 16, cp = 32;
    rcCard = {pad, pad, w - pad, h - pad};

    // Header
    int hx = rcCard.left + cp;
    int hy = rcCard.top + 28;
    rcTitleIcon = {hx, hy, hx + 44, hy + 44};
    rcTitleText = {hx + 58, hy - 4, rcCard.right - cp - 110, hy + 22};
    rcSubText   = {hx + 58, hy + 22, rcCard.right - cp - 110, hy + 46};
    rcSettings  = {rcCard.right - cp - 96, hy + 4, rcCard.right - cp, hy + 4 + 38};

    // Options bar
    int yOpt = rcCard.top + 28 + 56 + 12;
    rcOpt = {rcCard.left + cp, yOpt, rcCard.right - cp, yOpt + 64};

    // Editor area
    int yEd  = rcOpt.bottom + 16;
    int yBtn = rcCard.bottom - cp - 56;
    int edBot = yBtn - 20;
    int colGap = 16;
    int colW = (rcCard.right - rcCard.left - cp * 2 - colGap) / 2;
    rcInCard  = {rcCard.left + cp, yEd, rcCard.left + cp + colW, edBot};
    rcOutCard = {rcInCard.right + colGap, yEd, rcInCard.right + colGap + colW, edBot};
    rcInHead  = {rcInCard.left, rcInCard.top, rcInCard.right, rcInCard.top + 48};
    rcOutHead = {rcOutCard.left, rcOutCard.top, rcOutCard.right, rcOutCard.top + 48};
    rcInBody  = {rcInCard.left, rcInHead.bottom, rcInCard.right, rcInCard.bottom};
    rcOutBody = {rcOutCard.left, rcOutHead.bottom, rcOutCard.right, rcOutCard.bottom};
    rcInCount  = {rcInCard.right - 110, rcInCard.top, rcInCard.right - 18, rcInHead.bottom};
    rcOutCount = {rcOutCard.right - 110, rcOutCard.top, rcOutCard.right - 18, rcOutHead.bottom};

    // EDIT placement
    int eP = 16;
    SetWindowPos(hInput, NULL, rcInBody.left + eP, rcInBody.top + 8,
        rcInBody.right - rcInBody.left - eP * 2, rcInBody.bottom - rcInBody.top - eP - 8, SWP_NOZORDER);
    SetWindowPos(hOutput, NULL, rcOutBody.left + eP, rcOutBody.top + 8,
        rcOutBody.right - rcOutBody.left - eP * 2, rcOutBody.bottom - rcOutBody.top - eP - 8, SWP_NOZORDER);

    // Settings button
    SetWindowPos(hBtnSettings, NULL, rcSettings.left, rcSettings.top,
        rcSettings.right - rcSettings.left, rcSettings.bottom - rcSettings.top, SWP_NOZORDER);

    // Font-size slider — appears just below the settings button
    int sW = 220, sH = 28;
    SetWindowPos(hFontSlider, NULL,
        rcSettings.right - sW, rcSettings.bottom + 8, sW, sH, SWP_NOZORDER);

    // Checkboxes
    int chkH = 24;
    int chkY = rcOpt.top + (64 - chkH) / 2;
    int totalW = rcOpt.right - rcOpt.left - 48;
    HDC hdc = GetDC(g_hWnd);
    HFONT old = (HFONT)SelectObject(hdc, hFontUI);
    int widths[5], sumW = 0;
    for (int i = 0; i < 5; i++) {
        SIZE sz;
        GetTextExtentPoint32(hdc, CHK_LABELS[i], (int)wcslen(CHK_LABELS[i]), &sz);
        widths[i] = 18 + 8 + sz.cx + 4;
        sumW += widths[i];
    }
    SelectObject(hdc, old);
    ReleaseDC(g_hWnd, hdc);
    int gap = (totalW - sumW) / 4;
    if (gap < 8) gap = 8;
    int xCur = rcOpt.left + 24;
    HWND chks[5] = {hChkNewline, hChkIndent, hChkMD, hChkSpaces, hChkPara};
    for (int i = 0; i < 5; i++) {
        rcChk[i] = {xCur, chkY, xCur + widths[i], chkY + chkH};
        SetWindowPos(chks[i], NULL, rcChk[i].left, rcChk[i].top,
            widths[i], chkH, SWP_NOZORDER);
        xCur += widths[i] + gap;
    }

    // Bottom buttons
    int bw = 130, bh = 44, bgap = 14;
    int total = bw * 3 + bgap * 2;
    int bx = (w - total) / 2;
    rcBtnP = {bx, yBtn, bx + bw, yBtn + bh};
    rcBtnC = {bx + bw + bgap, yBtn, bx + bw * 2 + bgap, yBtn + bh};
    rcBtnX = {bx + bw * 2 + bgap * 2, yBtn, bx + bw * 3 + bgap * 2, yBtn + bh};
    SetWindowPos(hBtnProcess, NULL, rcBtnP.left, rcBtnP.top, bw, bh, SWP_NOZORDER);
    SetWindowPos(hBtnCopy,    NULL, rcBtnC.left, rcBtnC.top, bw, bh, SWP_NOZORDER);
    SetWindowPos(hBtnClear,   NULL, rcBtnX.left, rcBtnX.top, bw, bh, SWP_NOZORDER);
}

// ---------- Paint ----------
static void OnPaint(HWND hWnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hWnd, &ps);
    RECT rc; GetClientRect(hWnd, &rc);

    // Double-buffer
    HDC mem = CreateCompatibleDC(hdc);
    HBITMAP bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
    HGDIOBJ ob = SelectObject(mem, bmp);

    // Background gradient
    GradVert(mem, rc, C_BG_TOP, C_BG_BOT);

    // Outer card
    FillRound(mem, rcCard, 24, C_CARD, C_BORDER_LT);

    // Title icon (purple rounded square)
    FillRound(mem, rcTitleIcon, 16, C_PRIMARY, C_PRIMARY);
    DrawTxt(mem, L"✦", rcTitleIcon, hFontSymBig, C_WHITE,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    // Title & subtitle
    DrawTxt(mem, L"文本清理工具", rcTitleText, hFontTitle, C_TEXT,
        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    DrawTxt(mem, L"智能清理文本内容，去除冗余信息，提升文本质量",
        rcSubText, hFontSubtitle, C_SUBTEXT,
        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    // Options card
    FillRound(mem, rcOpt, 18, C_CARD, C_BORDER);

    // Editor cards
    FillRound(mem, rcInCard, 22, C_CARD, C_BORDER);
    FillRound(mem, rcOutCard, 22, C_CARD, C_BORDER);

    // Header gradient strips clipped to card rounded region
    HRGN rIn = CreateRoundRectRgn(rcInCard.left, rcInCard.top,
        rcInCard.right + 1, rcInCard.bottom + 1, 22, 22);
    SelectClipRgn(mem, rIn);
    GradVert(mem, rcInHead, C_HEAD_TOP, C_HEAD_BOT);
    SelectClipRgn(mem, NULL);
    DeleteObject(rIn);

    HRGN rOut = CreateRoundRectRgn(rcOutCard.left, rcOutCard.top,
        rcOutCard.right + 1, rcOutCard.bottom + 1, 22, 22);
    SelectClipRgn(mem, rOut);
    GradVert(mem, rcOutHead, C_HEAD_TOP, C_HEAD_BOT);
    SelectClipRgn(mem, NULL);
    DeleteObject(rOut);

    // Bottom border under header strip
    HPEN pen = CreatePen(PS_SOLID, 1, C_BORDER);
    HPEN oldPen = (HPEN)SelectObject(mem, pen);
    MoveToEx(mem, rcInHead.left, rcInHead.bottom - 1, NULL);
    LineTo(mem, rcInHead.right, rcInHead.bottom - 1);
    MoveToEx(mem, rcOutHead.left, rcOutHead.bottom - 1, NULL);
    LineTo(mem, rcOutHead.right, rcOutHead.bottom - 1);
    SelectObject(mem, oldPen);
    DeleteObject(pen);

    // Header icons / labels
    RECT ir = {rcInHead.left + 18, rcInHead.top, rcInHead.left + 42, rcInHead.bottom};
    DrawTxt(mem, L"", ir, hFontMD, C_PRIMARY,
        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    RECT lr = {rcInHead.left + 46, rcInHead.top, rcInHead.left + 240, rcInHead.bottom};
    DrawTxt(mem, L"输入文本", lr, hFontUIB, C_TEXT,
        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    ir = {rcOutHead.left + 18, rcOutHead.top, rcOutHead.left + 42, rcOutHead.bottom};
    DrawTxt(mem, L"✦", ir, hFontSym, C_PRIMARY,
        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    lr = {rcOutHead.left + 46, rcOutHead.top, rcOutHead.left + 240, rcOutHead.bottom};
    DrawTxt(mem, L"输出结果", lr, hFontUIB, C_TEXT,
        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    // Counters
    wchar_t buf[64];
    swprintf_s(buf, L"%d 字符", g_inCount);
    DrawTxt(mem, buf, rcInCount, hFontCount, C_MUTED,
        DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    swprintf_s(buf, L"%d 字符", g_outCount);
    DrawTxt(mem, buf, rcOutCount, hFontCount, C_MUTED,
        DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    // Copyright (bottom-right, gray)
    RECT rcCopy = {rcCard.left + 24, rcCard.bottom - 28, rcCard.right - 24, rcCard.bottom - 8};
    DrawTxt(mem, L"Copyright@kishars", rcCopy, hFontCount, C_MUTED,
        DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    // Slider caption when visible
    if (g_sliderVisible) {
        wchar_t sbuf[48];
        swprintf_s(sbuf, L"字号  %d%%", g_fontScale);
        RECT rcSC = {rcSettings.right - 220, rcSettings.bottom + 8 + 30,
                     rcSettings.right, rcSettings.bottom + 8 + 48};
        DrawTxt(mem, sbuf, rcSC, hFontCount, C_SUBTEXT,
            DT_RIGHT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
    }

    // Blit
    BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, ob);
    DeleteObject(bmp);
    DeleteDC(mem);
    EndPaint(hWnd, &ps);
}

// ---------- Owner-draw ----------
static void DrawCheckbox(LPDRAWITEMSTRUCT dis, int idx) {
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    bool checked = g_chkState[idx];

    HBRUSH hBg = CreateSolidBrush(C_CARD);
    FillRect(hdc, &rc, hBg);
    DeleteObject(hBg);

    int bs = 18;
    int by = (rc.bottom - rc.top - bs) / 2;
    RECT box = {rc.left, rc.top + by, rc.left + bs, rc.top + by + bs};
    if (checked) {
        FillRound(hdc, box, 6, C_PRIMARY, C_PRIMARY);
        // checkmark
        HPEN pen = CreatePen(PS_SOLID, 2, C_WHITE);
        HPEN oldPen = (HPEN)SelectObject(hdc, pen);
        POINT pts[3] = {
            {box.left + 4, box.top + 9},
            {box.left + 8, box.top + 13},
            {box.left + 14, box.top + 5}
        };
        Polyline(hdc, pts, 3);
        SelectObject(hdc, oldPen);
        DeleteObject(pen);
    } else {
        FillRound(hdc, box, 6, C_WHITE, C_CHK_BORDER);
    }

    RECT lab = {rc.left + bs + 8, rc.top, rc.right, rc.bottom};
    DrawTxt(hdc, CHK_LABELS[idx], lab, hFontUI, C_TEXT,
        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    if (dis->itemState & ODS_FOCUS) DrawFocusRect(hdc, &rc);
}

static void DrawAppButton(LPDRAWITEMSTRUCT dis, int kind) {
    // 0=process(primary) 1=copy 2=clear 3=settings
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    bool pressed = (dis->itemState & ODS_SELECTED) != 0;

    HBRUSH bg = CreateSolidBrush(C_CARD);
    FillRect(hdc, &rc, bg);
    DeleteObject(bg);

    wchar_t buf[64]; GetWindowText(dis->hwndItem, buf, 64);

    if (kind == 0) {
        COLORREF fill = pressed ? C_PRIMARY_HV : C_PRIMARY;
        FillRound(hdc, rc, 16, fill, fill);
        // measure label width to center icon+text
        HFONT old = (HFONT)SelectObject(hdc, hFontUIB);
        SIZE sz; GetTextExtentPoint32(hdc, buf, (int)wcslen(buf), &sz);
        SelectObject(hdc, old);
        int iconW = 22, gap = 8;
        int totalW = iconW + gap + sz.cx;
        int sx = rc.left + (rc.right - rc.left - totalW) / 2;
        RECT ir = {sx, rc.top, sx + iconW, rc.bottom};
        DrawTxt(hdc, L"✦", ir, hFontSym, C_WHITE,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        RECT tr = {sx + iconW + gap, rc.top, rc.right, rc.bottom};
        DrawTxt(hdc, buf, tr, hFontUIB, C_WHITE,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    } else if (kind == 1 || kind == 2) {
        COLORREF fill = pressed ? C_BTN_PRESS : C_WHITE;
        FillRound(hdc, rc, 16, fill, C_BORDER);
        const wchar_t* icon = (kind == 1) ? L"" : L"";
        HFONT old = (HFONT)SelectObject(hdc, hFontUI);
        SIZE sz; GetTextExtentPoint32(hdc, buf, (int)wcslen(buf), &sz);
        SelectObject(hdc, old);
        int iconW = 22, gap = 8;
        int totalW = iconW + gap + sz.cx;
        int sx = rc.left + (rc.right - rc.left - totalW) / 2;
        RECT ir = {sx, rc.top, sx + iconW, rc.bottom};
        DrawTxt(hdc, icon, ir, hFontMD, C_TEXT,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        RECT tr = {sx + iconW + gap, rc.top, rc.right, rc.bottom};
        DrawTxt(hdc, buf, tr, hFontUI, C_TEXT,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    } else if (kind == 3) {
        COLORREF fill = pressed ? C_BTN_PRESS : C_WHITE;
        FillRound(hdc, rc, 14, fill, C_BORDER);
        HFONT old = (HFONT)SelectObject(hdc, hFontUI);
        SIZE sz; GetTextExtentPoint32(hdc, L"设置", 2, &sz);
        SelectObject(hdc, old);
        int iconW = 18, gap = 6;
        int totalW = iconW + gap + sz.cx;
        int sx = rc.left + (rc.right - rc.left - totalW) / 2;
        RECT ir = {sx, rc.top, sx + iconW, rc.bottom};
        DrawTxt(hdc, L"", ir, hFontMD, C_TEXT,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        RECT tr = {sx + iconW + gap, rc.top, rc.right, rc.bottom};
        DrawTxt(hdc, L"设置", tr, hFontUI, C_TEXT,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }
}

// ---------- EDIT subclass for placeholder ----------
LRESULT CALLBACK EditProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_PAINT) {
        LRESULT r = CallWindowProc(g_oldEditProc, hWnd, msg, wp, lp);
        if (GetWindowTextLength(hWnd) == 0 && GetFocus() != hWnd) {
            HDC hdc = GetDC(hWnd);
            RECT rc; GetClientRect(hWnd, &rc);
            rc.left += 2; rc.top += 2;
            HFONT old = (HFONT)SelectObject(hdc, hFontUI);
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, C_MUTED);
            LPCWSTR ph = (hWnd == hInput)
                ? L"在此粘贴需要处理的文本..."
                : L"处理结果将显示在这里...";
            DrawText(hdc, ph, -1, &rc, DT_LEFT | DT_TOP | DT_NOPREFIX);
            SelectObject(hdc, old);
            ReleaseDC(hWnd, hdc);
        }
        return r;
    }
    if (msg == WM_SETFOCUS || msg == WM_KILLFOCUS)
        InvalidateRect(hWnd, NULL, TRUE);
    return CallWindowProc(g_oldEditProc, hWnd, msg, wp, lp);
}

// ---------- Fonts ----------
static HFONT MkFont(int h, int w, LPCWSTR name) {
    return CreateFont(h, 0, 0, 0, w, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH, name);
}

static void RebuildFonts(bool firstTime) {
    int s = g_fontScale;
    auto sc = [s](int v){ return v * s / 100; };
    HFONT nSub   = MkFont(sc(15), FW_NORMAL,   L"黑体");
    HFONT nUI    = MkFont(sc(16), FW_NORMAL,   L"黑体");
    HFONT nUIB   = MkFont(sc(16), FW_SEMIBOLD, L"黑体");
    HFONT nMono  = MkFont(sc(15), FW_NORMAL,   L"黑体");
    HFONT nMD    = MkFont(sc(16), FW_NORMAL,   L"Segoe MDL2 Assets");
    HFONT nSym   = MkFont(sc(16), FW_NORMAL,   L"Segoe UI Symbol");
    HFONT nCount = MkFont(sc(14), FW_NORMAL,   L"黑体");
    if (!firstTime) {
        DeleteObject(hFontSubtitle); DeleteObject(hFontUI); DeleteObject(hFontUIB);
        DeleteObject(hFontMono); DeleteObject(hFontMD); DeleteObject(hFontSym);
        DeleteObject(hFontCount);
    }
    hFontSubtitle = nSub; hFontUI = nUI; hFontUIB = nUIB;
    hFontMono = nMono; hFontMD = nMD; hFontSym = nSym; hFontCount = nCount;
    if (!firstTime) {
        SendMessage(hInput,  WM_SETFONT, (WPARAM)hFontMono, TRUE);
        SendMessage(hOutput, WM_SETFONT, (WPARAM)hFontMono, TRUE);
    }
}

// ---------- WndProc ----------
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_BTN_PROCESS: doProcess(); break;
        case IDC_BTN_COPY:    doCopy();    break;
        case IDC_BTN_CLEAR:   doClear();   break;
        case IDC_INPUT:
            if (HIWORD(wp) == EN_CHANGE) doProcess();
            break;
        case IDC_CHK_NEWLINE: case IDC_CHK_INDENT: case IDC_CHK_MD:
        case IDC_CHK_SPACES:  case IDC_CHK_PARA:
            if (HIWORD(wp) == BN_CLICKED) {
                int idx = LOWORD(wp) - IDC_CHK_NEWLINE;
                g_chkState[idx] = !g_chkState[idx];
                InvalidateRect((HWND)lp, NULL, FALSE);
                doProcess();
            }
            break;
        case IDC_BTN_SETTINGS:
            if (HIWORD(wp) == BN_CLICKED) {
                g_sliderVisible = !g_sliderVisible;
                ShowWindow(hFontSlider, g_sliderVisible ? SW_SHOW : SW_HIDE);
                InvalidateRect(hWnd, NULL, FALSE);
            }
            break;
        }
        break;
    case WM_DRAWITEM: {
        LPDRAWITEMSTRUCT d = (LPDRAWITEMSTRUCT)lp;
        switch (d->CtlID) {
        case IDC_CHK_NEWLINE: DrawCheckbox(d, 0); return TRUE;
        case IDC_CHK_INDENT:  DrawCheckbox(d, 1); return TRUE;
        case IDC_CHK_MD:      DrawCheckbox(d, 2); return TRUE;
        case IDC_CHK_SPACES:  DrawCheckbox(d, 3); return TRUE;
        case IDC_CHK_PARA:    DrawCheckbox(d, 4); return TRUE;
        case IDC_BTN_PROCESS: DrawAppButton(d, 0); return TRUE;
        case IDC_BTN_COPY:    DrawAppButton(d, 1); return TRUE;
        case IDC_BTN_CLEAR:   DrawAppButton(d, 2); return TRUE;
        case IDC_BTN_SETTINGS:DrawAppButton(d, 3); return TRUE;
        }
        break;
    }
    case WM_TIMER:
        if (wp == 1) {
            SetWindowText(hBtnCopy, L"复制结果");
            KillTimer(hWnd, 1);
        }
        break;
    case WM_HSCROLL:
        if ((HWND)lp == hFontSlider) {
            int pos = (int)SendMessage(hFontSlider, TBM_GETPOS, 0, 0);
            if (pos != g_fontScale) {
                g_fontScale = pos;
                RebuildFonts(false);
                RECT rc; GetClientRect(hWnd, &rc);
                Layout(rc.right, rc.bottom);
                InvalidateRect(hWnd, NULL, FALSE);
            }
        }
        break;
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORSTATIC:
        SetBkColor((HDC)wp, C_WHITE);
        SetTextColor((HDC)wp, C_TEXT);
        return (LRESULT)hBrushWhite;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        OnPaint(hWnd);
        return 0;
    case WM_SIZE: {
        int w = LOWORD(lp), h = HIWORD(lp);
        if (w > 100 && h > 100) {
            Layout(w, h);
            InvalidateRect(hWnd, NULL, FALSE);
        }
        break;
    }
    case WM_GETMINMAXINFO: {
        MINMAXINFO* mmi = (MINMAXINFO*)lp;
        mmi->ptMinTrackSize.x = 980;
        mmi->ptMinTrackSize.y = 660;
        return 0;
    }
    case WM_DESTROY:
        DeleteObject(hFontTitle); DeleteObject(hFontSubtitle);
        DeleteObject(hFontUI); DeleteObject(hFontUIB);
        DeleteObject(hFontMono); DeleteObject(hFontMD);
        DeleteObject(hFontSym); DeleteObject(hFontSymBig);
        DeleteObject(hFontCount);
        DeleteObject(hBrushWhite);
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, msg, wp, lp);
    }
    return 0;
}

// ---------- WinMain ----------
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
    g_hInst = hInst;
    SetProcessDPIAware();
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_WIN95_CLASSES | ICC_BAR_CLASSES };
    InitCommonControlsEx(&icc);

    // Fonts
    hFontTitle  = MkFont(28, FW_BOLD,   L"黑体");
    hFontSymBig = MkFont(24, FW_NORMAL, L"Segoe UI Symbol");
    RebuildFonts(true);

    hBrushWhite = CreateSolidBrush(C_WHITE);

    WNDCLASSEX wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hbrBackground = NULL;
    wc.lpszClassName = L"TextCleanerWnd";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    RegisterClassEx(&wc);

    g_hWnd = CreateWindowEx(WS_EX_APPWINDOW, L"TextCleanerWnd", L"文本清理工具",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 1200, 800, NULL, NULL, hInst, NULL);

    // Settings button (top-right)
    hBtnSettings = CreateWindow(L"BUTTON", L"设置",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        0, 0, 96, 38, g_hWnd, (HMENU)IDC_BTN_SETTINGS, hInst, NULL);

    // Font-size slider (hidden until settings clicked)
    hFontSlider = CreateWindow(TRACKBAR_CLASS, L"",
        WS_CHILD | TBS_HORZ | TBS_NOTICKS | TBS_BOTH,
        0, 0, 220, 28, g_hWnd, (HMENU)IDC_FONT_SLIDER, hInst, NULL);
    SendMessage(hFontSlider, TBM_SETRANGE, TRUE, MAKELPARAM(70, 180));
    SendMessage(hFontSlider, TBM_SETPOS,   TRUE, g_fontScale);
    SendMessage(hFontSlider, TBM_SETPAGESIZE, 0, 10);

    // Checkboxes
    HWND* arr[5] = { &hChkNewline, &hChkIndent, &hChkMD, &hChkSpaces, &hChkPara };
    int ids[5] = { IDC_CHK_NEWLINE, IDC_CHK_INDENT, IDC_CHK_MD, IDC_CHK_SPACES, IDC_CHK_PARA };
    for (int i = 0; i < 5; i++) {
        *arr[i] = CreateWindow(L"BUTTON", CHK_LABELS[i],
            WS_CHILD | WS_VISIBLE | BS_OWNERDRAW | BS_NOTIFY,
            0, 0, 100, 24, g_hWnd, (HMENU)(UINT_PTR)ids[i], hInst, NULL);
    }

    // EDIT controls
    hInput = CreateWindowEx(0, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,
        0, 0, 100, 100, g_hWnd, (HMENU)IDC_INPUT, hInst, NULL);
    SendMessage(hInput, WM_SETFONT, (WPARAM)hFontMono, TRUE);

    hOutput = CreateWindowEx(0, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
        0, 0, 100, 100, g_hWnd, (HMENU)IDC_OUTPUT, hInst, NULL);
    SendMessage(hOutput, WM_SETFONT, (WPARAM)hFontMono, TRUE);

    g_oldEditProc = (WNDPROC)SetWindowLongPtr(hInput, GWLP_WNDPROC, (LONG_PTR)EditProc);
    SetWindowLongPtr(hOutput, GWLP_WNDPROC, (LONG_PTR)EditProc);

    // Bottom buttons
    hBtnProcess = CreateWindow(L"BUTTON", L"处理",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW | BS_PUSHBUTTON,
        0, 0, 130, 44, g_hWnd, (HMENU)IDC_BTN_PROCESS, hInst, NULL);
    hBtnCopy = CreateWindow(L"BUTTON", L"复制结果",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW | BS_PUSHBUTTON,
        0, 0, 130, 44, g_hWnd, (HMENU)IDC_BTN_COPY, hInst, NULL);
    hBtnClear = CreateWindow(L"BUTTON", L"清空",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW | BS_PUSHBUTTON,
        0, 0, 130, 44, g_hWnd, (HMENU)IDC_BTN_CLEAR, hInst, NULL);

    g_ready = true;

    ShowWindow(g_hWnd, nCmdShow);
    UpdateWindow(g_hWnd);

    RECT rc; GetClientRect(g_hWnd, &rc);
    Layout(rc.right, rc.bottom);
    InvalidateRect(g_hWnd, NULL, TRUE);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}
