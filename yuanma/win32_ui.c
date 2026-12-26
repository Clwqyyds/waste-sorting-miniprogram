#include "win32_ui.h"
#include "api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <wchar.h>

#define WIN_W 960
#define WIN_H 640
#define PANEL_W 936
#define PANEL_H 538
#define PANEL_COUNT 6
#define UI_MAX_ROWS 200
#define UI_LIST_LEN 256

/* 面板编号 */
#define PANEL_LOGIN  0
#define PANEL_QUERY  1
#define PANEL_QUIZ   2
#define PANEL_REDEEM 3
#define PANEL_RANK   4
#define PANEL_ADMIN  5

/* 公共栏与导航控件 ID */
#define ID_BTN_LOGOUT  100
#define ID_NAV_QUERY   101
#define ID_NAV_QUIZ    102
#define ID_NAV_REDEEM  103
#define ID_NAV_RANK    104
#define ID_NAV_ADMIN   105
#define ID_ST_TITLE    106
#define ID_ST_STATUS   107
#define ID_BTN_EXIT    108
#define ID_ST_HEADER   900
#define ID_ST_HINT     901

/* 主题配色 */
#define CLR_BANNER   RGB(31, 78, 121)
#define CLR_NAV      RGB(46, 117, 182)
#define CLR_NAV_ACT  RGB(23, 61, 98)
#define CLR_BODY     RGB(238, 243, 248)
#define CLR_WHITE    RGB(255, 255, 255)
#define CLR_TEXT     RGB(51, 51, 51)
#define CLR_PRIMARY  RGB(46, 117, 182)
#define CLR_PRIM_HOV RGB(31, 91, 150)
#define CLR_BLUE     RGB(46, 117, 182)
#define CLR_RED      RGB(192, 0, 0)
#define CLR_GREEN    RGB(84, 130, 53)
#define CLR_GRAY     RGB(112, 112, 112)
#define CLR_INFO     RGB(234, 243, 251)
#define CLR_WARN     RGB(255, 244, 214)
#define CLR_DISABLED RGB(190, 198, 206)

/* 登录面板 */
#define ID_EDIT_ID      1001
#define ID_EDIT_PWD     1002
#define ID_EDIT_PWD2    1003
#define ID_BTN_LOGIN    1004
#define ID_ST_LOGIN_TIP 1006
#define ID_BTN_MODE_LOGIN 1007
#define ID_BTN_MODE_REG   1008
#define ID_ST_CONFIRM     1009
#define ID_ST_ID_LABEL    1010
#define ID_ST_PWD_LABEL   1011

#define ANIM_TIMER_ID 2
#define ANIM_INTERVAL 15
#define ANIM_DURATION 320
#define TIMER_ID   1
#define TIMER_MS   55

/* 查询面板 */
#define ID_EDIT_KEYWORD 2001
#define ID_COMBO_BIN    2002
#define ID_BTN_QUERY    2003
#define ID_ST_QUERY_TIP 2004
#define ID_LIST_QUERY   2005

/* 答题面板 */
#define ID_ST_QUEST    3001
#define ID_BTN_BIN0    3002
#define ID_BTN_BIN1    3003
#define ID_BTN_BIN2    3004
#define ID_BTN_BIN3    3005
#define ID_ST_QSTATUS  3006
#define ID_ST_FEEDBACK 3007
#define ID_BTN_NEXT    3008

/* 兑换面板 */
#define ID_ST_POINTS    4001
#define ID_LIST_PRIZES  4002
#define ID_BTN_REDEEM   4003
#define ID_ST_REDEEMTIP 4004

/* 排行榜面板 */
#define ID_LIST_RANK   5002
#define ID_BTN_MYREC   5003
#define ID_ST_MYSTATS  5004
#define ID_LIST_MYREC  5005

/* 管理面板 */
#define ID_ST_GTITLE    6001
#define ID_LIST_GARBAGE 6002
#define ID_EDIT_G_NAME  6004
#define ID_COMBO_G_BIN  6006
#define ID_EDIT_G_PTS   6008
#define ID_EDIT_G_GUIDE 6010
#define ID_BTN_G_ADD    6011
#define ID_BTN_G_MOD    6012
#define ID_BTN_G_DEL    6013
#define ID_ST_ADMINTIP  6014
#define ID_BTN_G_ALL    6015
#define ID_BTN_G_RESTORE 6016
#define ID_LIST_G_ALL   6017

typedef struct UiState {
    AppContext *ctx;
    HINSTANCE   hInst;
    HWND        hwnd;
    HFONT       hFont;
    HFONT       hFontTitle;
    HFONT       hFontBold;
    HBRUSH      brBanner;
    HBRUSH      brNav;
    HBRUSH      brBody;
    HBRUSH      brWhite;
    HBRUSH      brInfo;
    HBRUSH      brWarn;
    HBRUSH      brAccent;
    HBRUSH      brShimmer[32];
    HWND        viewport;
    HWND        panels[PANEL_COUNT];
    HMODULE     hMsimg;
    BOOL (WINAPI *pfnGradientFill)(HDC, PTRIVERTEX, ULONG, PVOID, ULONG, ULONG);
    int         currentPanel;
    int         animating;
    int         animOld;
    int         animNew;
    int         animDir;
    DWORD       animStart;
    int         animFromNav;
    int         animToNav;
    int         navX;
    int         hoverId;
    int         highlightFrames;
    int         shimmerPos;
    int         pulsePhase;
    int         loginMode;      /* 0 登录，1 注册 */
    char        lastQuizItem[NAME_LEN];
    ApiPrize    prizes[8];
    int         prizeCount;
} UiState;

/* UTF-8 转宽字符（调用方负责 free） */
static wchar_t *utf8ToWide(const char *s)
{
    int len;
    wchar_t *out;
    if (s == NULL) {
        s = "";
    }
    len = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    if (len <= 0) {
        len = 1;
    }
    out = (wchar_t *)malloc((size_t)len * sizeof(wchar_t));
    if (out == NULL) {
        return NULL;
    }
    MultiByteToWideChar(CP_UTF8, 0, s, -1, out, len);
    out[len - 1] = L'\0';
    return out;
}

static void wideToUtf8(const wchar_t *s, char *buf, int size)
{
    if (size <= 0) {
        return;
    }
    buf[0] = '\0';
    WideCharToMultiByte(CP_UTF8, 0, s, -1, buf, size, NULL, NULL);
    buf[size - 1] = '\0';
}

/* 线性混合两种颜色，ratio 范围 0~255 */
static COLORREF blendColor(COLORREF a, COLORREF b, int ratio)
{
    int r, g, bl;
    if (ratio < 0) { ratio = 0; }
    if (ratio > 255) { ratio = 255; }
    r = GetRValue(a) + (GetRValue(b) - GetRValue(a)) * ratio / 255;
    g = GetGValue(a) + (GetGValue(b) - GetGValue(a)) * ratio / 255;
    bl = GetBValue(a) + (GetBValue(b) - GetBValue(a)) * ratio / 255;
    return RGB(r, g, bl);
}

/* 用 msimg32 的 GradientFill 绘制线性渐变矩形 */
static void fillGradient(UiState *st, HDC dc, int x, int y, int w, int h,
                         COLORREF c1, COLORREF c2, ULONG mode)
{
    TRIVERTEX v[2];
    GRADIENT_RECT g;
    if (st == NULL || st->pfnGradientFill == NULL) {
        return;
    }
    v[0].x = (LONG)x;
    v[0].y = (LONG)y;
    v[0].Red = (COLOR16)(GetRValue(c1) << 8);
    v[0].Green = (COLOR16)(GetGValue(c1) << 8);
    v[0].Blue = (COLOR16)(GetBValue(c1) << 8);
    v[0].Alpha = 0;
    v[1].x = (LONG)(x + w);
    v[1].y = (LONG)(y + h);
    v[1].Red = (COLOR16)(GetRValue(c2) << 8);
    v[1].Green = (COLOR16)(GetGValue(c2) << 8);
    v[1].Blue = (COLOR16)(GetBValue(c2) << 8);
    v[1].Alpha = 0;
    g.UpperLeft = 0;
    g.LowerRight = 1;
    st->pfnGradientFill(dc, v, 2, &g, 1, mode);
}

static COLORREF lighten(COLORREF c, int delta)
{
    int r = GetRValue(c) + delta;
    int g = GetGValue(c) + delta;
    int bl = GetBValue(c) + delta;
    if (r > 255) { r = 255; }
    if (g > 255) { g = 255; }
    if (bl > 255) { bl = 255; }
    return RGB(r, g, bl);
}

static int navIndicatorForPanel(int panel)
{
    switch (panel) {
    case PANEL_QUERY:  return 16;
    case PANEL_QUIZ:   return 166;
    case PANEL_REDEEM: return 316;
    case PANEL_RANK:   return 466;
    case PANEL_ADMIN:  return 616;
    default:           return -1;
    }
}

static HWND findControlById(UiState *st, int id)
{
    HWND ctrl = GetDlgItem(st->hwnd, id);
    int i;
    if (ctrl != NULL) {
        return ctrl;
    }
    for (i = 0; i < PANEL_COUNT; i++) {
        ctrl = GetDlgItem(st->panels[i], id);
        if (ctrl != NULL) {
            return ctrl;
        }
    }
    return NULL;
}

/* 鼠标悬停按钮高亮 */
static void updateHover(UiState *st, HWND parent)
{
    POINT pt;
    HWND child;
    wchar_t cls[32];
    int id = 0;

    GetCursorPos(&pt);
    child = WindowFromPoint(pt);
    if (child != NULL && GetParent(child) == parent) {
        GetClassNameW(child, cls, 32);
        if (wcscmp(cls, L"BUTTON") == 0) {
            id = GetDlgCtrlID(child);
        }
    }
    if (id != st->hoverId) {
        HWND oldCtrl = findControlById(st, st->hoverId);
        if (oldCtrl != NULL) {
            InvalidateRect(oldCtrl, NULL, FALSE);
        }
        st->hoverId = id;
        if (id != 0) {
            InvalidateRect(child, NULL, FALSE);
        }
    }
}

static void setStaticWide(HWND ctrl, const wchar_t *text)
{
    if (ctrl != NULL) {
        SetWindowTextW(ctrl, text);
    }
}

static void setStaticUtf8(HWND ctrl, const char *utf8)
{
    wchar_t *w = utf8ToWide(utf8);
    if (w != NULL) {
        setStaticWide(ctrl, w);
        free(w);
    }
}

static void addListWide(HWND list, const wchar_t *text)
{
    SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)text);
}

static void addListUtf8(HWND list, const char *utf8)
{
    wchar_t *w = utf8ToWide(utf8);
    if (w != NULL) {
        addListWide(list, w);
        free(w);
    }
}

static void clearList(HWND list)
{
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
}

static void getEditUtf8(HWND edit, char *buf, int size)
{
    wchar_t w[LINE_LEN];
    GetWindowTextW(edit, w, LINE_LEN);
    wideToUtf8(w, buf, size);
}

static void showMsgUtf8(HWND hwnd, const char *msg, const wchar_t *caption, UINT type)
{
    wchar_t *w = utf8ToWide(msg);
    if (w != NULL) {
        MessageBoxW(hwnd, w, caption, type);
        free(w);
    }
}

static HWND addCtrl(UiState *st, HWND parent, const wchar_t *cls,
                    const wchar_t *text, DWORD style,
                    int x, int y, int w, int h, int id)
{
    DWORD realStyle = style;
    HFONT font = st->hFont;
    HWND hwnd;

    if (cls[0] == L'B') {
        realStyle = (style & ~(DWORD)BS_PUSHBUTTON) | BS_OWNERDRAW;
    }
    if (id == ID_ST_TITLE) {
        font = st->hFontTitle;
    } else if (id == ID_ST_HEADER || id == ID_ST_QUEST ||
               id == ID_ST_POINTS || id == ID_ST_GTITLE) {
        font = st->hFontBold;
    }
    hwnd = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | realStyle,
                           x, y, w, h, parent, (HMENU)(INT_PTR)id,
                           st->hInst, NULL);
    if (hwnd != NULL) {
        SendMessageW(hwnd, WM_SETFONT, (WPARAM)font, TRUE);
    }
    return hwnd;
}

/* 面板子类过程：把子控件的 WM_COMMAND/绘制消息转发给主窗口 */
static LRESULT CALLBACK PanelProc(HWND panel, UINT msg, WPARAM wParam, LPARAM lParam)
{
    UiState *st = (UiState *)GetWindowLongPtrW(panel, GWLP_USERDATA);
    if (st != NULL && st->hwnd != NULL) {
        if (msg == WM_ERASEBKGND) {
            RECT rc;
            GetClientRect(panel, &rc);
            fillGradient(st, (HDC)wParam, 0, 0, rc.right, rc.bottom,
                         RGB(255, 255, 255), RGB(243, 248, 253),
                         GRADIENT_FILL_RECT_V);
            return 1;
        }
        if (msg == WM_MOUSEMOVE) {
            if (!st->animating) {
                updateHover(st, panel);
            }
            return 0;
        }
        if (msg == WM_COMMAND || msg == WM_DRAWITEM ||
            msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLORLISTBOX ||
            msg == WM_CTLCOLORBTN) {
            return SendMessageW(st->hwnd, msg, wParam, lParam);
        }
    }
    return DefWindowProcW(panel, msg, wParam, lParam);
}

/* 视口子类：承载并裁剪左右滑动的各个面板 */
static LRESULT CALLBACK ViewportProc(HWND viewport, UINT msg, WPARAM wParam, LPARAM lParam)
{
    UiState *st = (UiState *)GetWindowLongPtrW(viewport, GWLP_USERDATA);
    if (st != NULL && st->hwnd != NULL) {
        if (msg == WM_ERASEBKGND) {
            RECT rc;
            GetClientRect(viewport, &rc);
            fillGradient(st, (HDC)wParam, 0, 0, rc.right, rc.bottom,
                         RGB(255, 255, 255), RGB(243, 248, 253),
                         GRADIENT_FILL_RECT_V);
            return 1;
        }
        if (msg == WM_MOUSEMOVE) {
            if (!st->animating) {
                updateHover(st, viewport);
            }
            return 0;
        }
    }
    return DefWindowProcW(viewport, msg, wParam, lParam);
}

static void addPanel(UiState *st, int index, int id)
{
    HWND panel = addCtrl(st, st->viewport, L"STATIC", NULL, 0,
                         0, 0, PANEL_W, PANEL_H, id);
    SetWindowLongPtrW(panel, GWLP_USERDATA, (LONG_PTR)st);
    SetWindowLongPtrW(panel, GWLP_WNDPROC, (LONG_PTR)PanelProc);
    st->panels[index] = panel;
    ShowWindow(panel, SW_HIDE);
}

static void addComboItem(HWND combo, const wchar_t *text)
{
    SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)text);
}

static void buildControls(UiState *st)
{
    HWND p;
    int i;

    /* 公共栏 */
    addCtrl(st, st->hwnd, L"STATIC", L"校园垃圾分类查询与积分系统",
            SS_LEFT, 16, 8, 380, 32, ID_ST_TITLE);
    addCtrl(st, st->hwnd, L"STATIC", L"当前状态：未登录（游客）",
            SS_LEFT, 410, 10, 300, 30, ID_ST_STATUS);
    addCtrl(st, st->hwnd, L"BUTTON", L"退出登录",
            BS_PUSHBUTTON, 720, 8, 110, 32, ID_BTN_LOGOUT);
    addCtrl(st, st->hwnd, L"BUTTON", L"退出系统",
            BS_PUSHBUTTON, 840, 8, 104, 32, ID_BTN_EXIT);

    addCtrl(st, st->hwnd, L"BUTTON", L"分类查询", BS_PUSHBUTTON, 16, 48, 140, 32, ID_NAV_QUERY);
    addCtrl(st, st->hwnd, L"BUTTON", L"答题赚积分", BS_PUSHBUTTON, 166, 48, 140, 32, ID_NAV_QUIZ);
    addCtrl(st, st->hwnd, L"BUTTON", L"积分兑换", BS_PUSHBUTTON, 316, 48, 140, 32, ID_NAV_REDEEM);
    addCtrl(st, st->hwnd, L"BUTTON", L"排行榜", BS_PUSHBUTTON, 466, 48, 140, 32, ID_NAV_RANK);
    addCtrl(st, st->hwnd, L"BUTTON", L"后台管理", BS_PUSHBUTTON, 616, 48, 140, 32, ID_NAV_ADMIN);

    /* 面板视口：固定大小的裁剪容器，面板在其中左右滑动 */
    st->viewport = addCtrl(st, st->hwnd, L"STATIC", NULL, WS_CLIPCHILDREN,
                           12, 90, PANEL_W, PANEL_H, 210);
    SetWindowLongPtrW(st->viewport, GWLP_USERDATA, (LONG_PTR)st);
    SetWindowLongPtrW(st->viewport, GWLP_WNDPROC, (LONG_PTR)ViewportProc);

    addPanel(st, PANEL_LOGIN, 200);
    addPanel(st, PANEL_QUERY, 201);
    addPanel(st, PANEL_QUIZ, 202);
    addPanel(st, PANEL_REDEEM, 203);
    addPanel(st, PANEL_RANK, 204);
    addPanel(st, PANEL_ADMIN, 205);

    /* 登录面板 */
    p = st->panels[PANEL_LOGIN];
    addCtrl(st, p, L"STATIC", L"欢迎使用校园垃圾分类查询与积分系统",
            SS_CENTER, 160, 42, 616, 44, ID_ST_HEADER);
    addCtrl(st, p, L"STATIC", L"学生请先用学号注册，登录后即可查询分类、随机答题赚积分并兑换奖品",
            SS_CENTER, 160, 90, 616, 28, ID_ST_HINT);
    addCtrl(st, p, L"BUTTON", L"登录", BS_PUSHBUTTON, 330, 124, 140, 34, ID_BTN_MODE_LOGIN);
    addCtrl(st, p, L"BUTTON", L"注册", BS_PUSHBUTTON, 490, 124, 140, 34, ID_BTN_MODE_REG);
    addCtrl(st, p, L"STATIC", L"学号：", SS_LEFT, 220, 148, 100, 28, ID_ST_ID_LABEL);
    addCtrl(st, p, L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 330, 146, 300, 32, ID_EDIT_ID);
    addCtrl(st, p, L"STATIC", L"密码：", SS_LEFT, 220, 198, 100, 28, ID_ST_PWD_LABEL);
    addCtrl(st, p, L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_PASSWORD, 330, 196, 300, 32, ID_EDIT_PWD);
    addCtrl(st, p, L"STATIC", L"确认密码：", SS_LEFT, 220, 248, 100, 28, ID_ST_CONFIRM);
    addCtrl(st, p, L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_PASSWORD, 330, 246, 300, 32, ID_EDIT_PWD2);
    addCtrl(st, p, L"BUTTON", L"登录", BS_PUSHBUTTON, 330, 308, 300, 40, ID_BTN_LOGIN);
    addCtrl(st, p, L"STATIC", L"提示：注册时两次输入的密码需保持一致。",
            SS_CENTER, 160, 372, 616, 30, ID_ST_LOGIN_TIP);

    /* 查询面板 */
    p = st->panels[PANEL_QUERY];
    addCtrl(st, p, L"STATIC", L"关键字：", SS_LEFT, 20, 16, 80, 28, 0);
    addCtrl(st, p, L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 105, 14, 300, 30, ID_EDIT_KEYWORD);
    addCtrl(st, p, L"STATIC", L"类别：", SS_LEFT, 430, 16, 60, 28, 0);
    addCtrl(st, p, L"COMBOBOX", L"", WS_BORDER | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
            495, 14, 200, 120, ID_COMBO_BIN);
    addCtrl(st, p, L"BUTTON", L"查询", BS_PUSHBUTTON, 715, 14, 110, 30, ID_BTN_QUERY);
    addCtrl(st, p, L"STATIC", L"支持精确、别名与模糊查询；关键字留空可按类别浏览全部。",
            SS_LEFT, 20, 56, 896, 28, ID_ST_QUERY_TIP);
    addCtrl(st, p, L"LISTBOX", L"", WS_BORDER | WS_VSCROLL | LBS_HASSTRINGS | LBS_NOINTEGRALHEIGHT,
            20, 92, 896, 420, ID_LIST_QUERY);
    addComboItem(GetDlgItem(p, ID_COMBO_BIN), L"全部");
    for (i = 0; i < BIN_TYPE_COUNT; i++) {
        wchar_t buf[32];
        wchar_t *name = utf8ToWide(binName(i));
        swprintf(buf, 32, L"%ls", name ? name : L"");
        addComboItem(GetDlgItem(p, ID_COMBO_BIN), buf);
        free(name);
    }
    SendMessageW(GetDlgItem(p, ID_COMBO_BIN), CB_SETCURSEL, 0, 0);

    /* 答题面板 */
    p = st->panels[PANEL_QUIZ];
    addCtrl(st, p, L"STATIC", L"【题目】准备中……", SS_LEFT, 20, 20, 896, 44, ID_ST_QUEST);
    addCtrl(st, p, L"BUTTON", L"0 可回收物", BS_PUSHBUTTON, 20, 80, 210, 46, ID_BTN_BIN0);
    addCtrl(st, p, L"BUTTON", L"1 有害垃圾", BS_PUSHBUTTON, 245, 80, 210, 46, ID_BTN_BIN1);
    addCtrl(st, p, L"BUTTON", L"2 厨余垃圾", BS_PUSHBUTTON, 470, 80, 210, 46, ID_BTN_BIN2);
    addCtrl(st, p, L"BUTTON", L"3 其他垃圾", BS_PUSHBUTTON, 695, 80, 210, 46, ID_BTN_BIN3);
    addCtrl(st, p, L"STATIC", L"今日累计得分：0/30    总积分：0", SS_LEFT, 20, 140, 896, 26, ID_ST_QSTATUS);
    addCtrl(st, p, L"STATIC", L"", SS_LEFT, 20, 176, 896, 80, ID_ST_FEEDBACK);
    addCtrl(st, p, L"BUTTON", L"下一题", BS_PUSHBUTTON, 20, 270, 160, 36, ID_BTN_NEXT);
    addCtrl(st, p, L"STATIC", L"规则：系统随机出题，同一物品当天首次答对才计分，每日上限 30 分。",
            SS_LEFT, 20, 330, 896, 36, 0);

    /* 兑换面板 */
    p = st->panels[PANEL_REDEEM];
    addCtrl(st, p, L"STATIC", L"当前积分：0", SS_LEFT, 20, 16, 500, 30, ID_ST_POINTS);
    addCtrl(st, p, L"LISTBOX", L"", WS_BORDER | WS_VSCROLL | LBS_HASSTRINGS | LBS_NOINTEGRALHEIGHT,
            20, 56, 500, 300, ID_LIST_PRIZES);
    addCtrl(st, p, L"BUTTON", L"兑换选中奖品", BS_PUSHBUTTON, 540, 56, 180, 36, ID_BTN_REDEEM);
    addCtrl(st, p, L"STATIC", L"请选择奖品后点击兑换。", SS_LEFT, 540, 108, 376, 100, ID_ST_REDEEMTIP);
    addCtrl(st, p, L"STATIC", L"兑换为单机模拟，不做库存管理；兑换成功后写入 redeem.dat。",
            SS_LEFT, 540, 230, 376, 80, 0);

    /* 排行榜面板 */
    p = st->panels[PANEL_RANK];
    addCtrl(st, p, L"STATIC", L"积分排行榜（前 10 名）", SS_LEFT, 20, 14, 440, 28, ID_ST_HEADER);
    addCtrl(st, p, L"LISTBOX", L"", WS_BORDER | WS_VSCROLL | LBS_HASSTRINGS | LBS_NOINTEGRALHEIGHT,
            20, 48, 440, 460, ID_LIST_RANK);
    addCtrl(st, p, L"BUTTON", L"我的答题明细", BS_PUSHBUTTON, 480, 48, 200, 34, ID_BTN_MYREC);
    addCtrl(st, p, L"STATIC", L"答题统计：暂无记录", SS_LEFT, 480, 92, 436, 36, ID_ST_MYSTATS);
    addCtrl(st, p, L"LISTBOX", L"", WS_BORDER | WS_VSCROLL | LBS_HASSTRINGS | LBS_NOINTEGRALHEIGHT,
            480, 136, 436, 372, ID_LIST_MYREC);

    /* 管理员面板 */
    p = st->panels[PANEL_ADMIN];
    addCtrl(st, p, L"STATIC", L"垃圾库（共 0 条）", SS_LEFT, 20, 12, 400, 26, ID_ST_GTITLE);
    addCtrl(st, p, L"LISTBOX", L"", WS_BORDER | WS_VSCROLL | LBS_HASSTRINGS | LBS_NOINTEGRALHEIGHT,
            20, 42, 430, 470, ID_LIST_GARBAGE);
    addCtrl(st, p, L"STATIC", L"物品名：", SS_LEFT, 470, 16, 80, 26, 0);
    addCtrl(st, p, L"EDIT", L"", WS_BORDER | WS_TABSTOP, 555, 14, 360, 28, ID_EDIT_G_NAME);
    addCtrl(st, p, L"STATIC", L"桶号：", SS_LEFT, 470, 56, 80, 26, 0);
    addCtrl(st, p, L"COMBOBOX", L"", WS_BORDER | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
            555, 54, 180, 100, ID_COMBO_G_BIN);
    addCtrl(st, p, L"STATIC", L"分值：", SS_LEFT, 750, 56, 60, 26, 0);
    addCtrl(st, p, L"EDIT", L"0", WS_BORDER | WS_TABSTOP, 815, 54, 100, 28, ID_EDIT_G_PTS);
    addCtrl(st, p, L"STATIC", L"投放指引：", SS_LEFT, 470, 100, 80, 26, 0);
    addCtrl(st, p, L"EDIT", L"", WS_BORDER | WS_TABSTOP, 555, 98, 360, 28, ID_EDIT_G_GUIDE);
    addCtrl(st, p, L"BUTTON", L"新增", BS_PUSHBUTTON, 470, 142, 130, 32, ID_BTN_G_ADD);
    addCtrl(st, p, L"BUTTON", L"修改", BS_PUSHBUTTON, 610, 142, 130, 32, ID_BTN_G_MOD);
    addCtrl(st, p, L"BUTTON", L"删除", BS_PUSHBUTTON, 750, 142, 130, 32, ID_BTN_G_DEL);
    addCtrl(st, p, L"STATIC", L"分值填 0 表示使用桶默认分值；名称支持别名。",
            SS_LEFT, 470, 186, 446, 40, ID_ST_ADMINTIP);
    addCtrl(st, p, L"BUTTON", L"查看全部用户与流水", BS_PUSHBUTTON, 470, 238, 210, 32, ID_BTN_G_ALL);
    addCtrl(st, p, L"BUTTON", L"恢复初始数据", BS_PUSHBUTTON, 695, 238, 220, 32, ID_BTN_G_RESTORE);
    addCtrl(st, p, L"LISTBOX", L"", WS_BORDER | WS_VSCROLL | LBS_HASSTRINGS | LBS_NOINTEGRALHEIGHT,
            470, 282, 446, 230, ID_LIST_G_ALL);
    ShowWindow(GetDlgItem(p, ID_LIST_G_ALL), SW_HIDE);

    p = st->panels[PANEL_ADMIN];
    for (i = 0; i < BIN_TYPE_COUNT; i++) {
        wchar_t buf[32];
        wchar_t *name = utf8ToWide(binName(i));
        swprintf(buf, 32, L"%d %ls", i, name ? name : L"");
        free(name);
        addComboItem(GetDlgItem(p, ID_COMBO_G_BIN), buf);
    }
    SendMessageW(GetDlgItem(p, ID_COMBO_G_BIN), CB_SETCURSEL, 0, 0);
}

static void refreshStatus(UiState *st)
{
    wchar_t buf[128];
    if (st->ctx->role == ROLE_GUEST) {
        swprintf(buf, 128, L"当前状态：未登录（游客）");
    } else if (st->ctx->role == ROLE_ADMIN) {
        swprintf(buf, 128, L"当前状态：管理员 %ls", L"admin");
    } else {
        User *u = userFind(&st->ctx->users, st->ctx->currentUserId);
        wchar_t *id = utf8ToWide(st->ctx->currentUserId);
        swprintf(buf, 128, L"当前状态：学号 %ls | 积分 %d",
                 id ? id : L"", u ? u->points : 0);
        free(id);
    }
    setStaticWide(GetDlgItem(st->hwnd, ID_ST_STATUS), buf);
}

static void updateNav(UiState *st)
{
    int role = st->ctx->role;
    ShowWindow(GetDlgItem(st->hwnd, ID_NAV_QUERY), SW_SHOW);
    ShowWindow(GetDlgItem(st->hwnd, ID_NAV_RANK), SW_SHOW);
    ShowWindow(GetDlgItem(st->hwnd, ID_NAV_QUIZ), role == ROLE_STUDENT ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(st->hwnd, ID_NAV_REDEEM), role == ROLE_STUDENT ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(st->hwnd, ID_NAV_ADMIN), role == ROLE_ADMIN ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(st->hwnd, ID_BTN_LOGOUT), role == ROLE_GUEST ? SW_HIDE : SW_SHOW);
    {
        int ids[5] = { ID_NAV_QUERY, ID_NAV_QUIZ, ID_NAV_REDEEM,
                       ID_NAV_RANK, ID_NAV_ADMIN };
        int i;
        for (i = 0; i < 5; i++) {
            InvalidateRect(GetDlgItem(st->hwnd, ids[i]), NULL, FALSE);
        }
    }
}

static void refreshQuery(UiState *st)
{
    HWND list = GetDlgItem(st->panels[PANEL_QUERY], ID_LIST_QUERY);
    ApiQueryRow rows[UI_MAX_ROWS];
    char key[NAME_LEN];
    char buf[API_MSG_LEN];
    char row[API_ROW_LEN];
    int sel, binFilter, n, i;

    getEditUtf8(GetDlgItem(st->panels[PANEL_QUERY], ID_EDIT_KEYWORD), key, sizeof(key));
    sel = (int)SendMessageW(GetDlgItem(st->panels[PANEL_QUERY], ID_COMBO_BIN), CB_GETCURSEL, 0, 0);
    binFilter = (sel <= 0) ? -1 : (sel - 1);
    n = apiQuery(st->ctx, key, binFilter, rows, UI_MAX_ROWS);
    clearList(list);
    if (n == 0) {
        addListWide(list, L"未找到匹配的物品。");
    }
    for (i = 0; i < n; i++) {
        Garbage tmp;
        strncpy(tmp.name, rows[i].name, NAME_LEN - 1);
        tmp.name[NAME_LEN - 1] = '\0';
        tmp.bin = rows[i].bin;
        strncpy(tmp.guide, rows[i].guide, GUIDE_LEN - 1);
        tmp.guide[GUIDE_LEN - 1] = '\0';
        tmp.points = rows[i].points;
        garbageFormatItem(&tmp, row, sizeof(row));
        addListUtf8(list, row);
    }
    if (strcmp(garbageAliasOf(key), key) != 0) {
        snprintf(buf, sizeof(buf), "已识别别名「%s」→「%s」，共 %d 条结果。",
                 key, n > 0 ? rows[0].name : "", n);
    } else {
        snprintf(buf, sizeof(buf), "共 %d 条结果。", n);
    }
    setStaticUtf8(GetDlgItem(st->panels[PANEL_QUERY], ID_ST_QUERY_TIP), buf);
}

static void startQuestion(UiState *st)
{
    HWND p = st->panels[PANEL_QUIZ];
    char item[NAME_LEN];
    char now[20];
    char today[11];
    wchar_t *wItem;
    wchar_t q[256];
    int i, todayPts;
    User *u = userFind(&st->ctx->users, st->ctx->currentUserId);

    if (!apiQuizPick(&st->ctx->gt, st->lastQuizItem, item, sizeof(item))) {
        setStaticWide(GetDlgItem(p, ID_ST_QUEST), L"垃圾库为空，无法出题，请联系管理员。");
        return;
    }
    strncpy(st->lastQuizItem, item, NAME_LEN - 1);
    st->lastQuizItem[NAME_LEN - 1] = '\0';
    wItem = utf8ToWide(item);
    swprintf(q, 256, L"【题目】请将「%ls」投入哪个垃圾桶？", wItem ? wItem : L"");
    free(wItem);
    setStaticWide(GetDlgItem(p, ID_ST_QUEST), q);
    setStaticWide(GetDlgItem(p, ID_ST_FEEDBACK), L"");
    st->highlightFrames = 12;

    getNowStr(now, sizeof(now));
    strncpy(today, now, 10);
    today[10] = '\0';
    todayPts = quizGetTodayPoints(FILE_QUIZ, st->ctx->currentUserId, today);
    swprintf(q, 256, L"今日累计得分：%d/%d    总积分：%d",
             todayPts, DAILY_POINT_LIMIT, u ? u->points : 0);
    setStaticWide(GetDlgItem(p, ID_ST_QSTATUS), q);

    for (i = ID_BTN_BIN0; i <= ID_BTN_BIN3; i++) {
        EnableWindow(GetDlgItem(p, i), TRUE);
    }
    EnableWindow(GetDlgItem(p, ID_BTN_NEXT), FALSE);
}

static void submitAnswer(UiState *st, int chosenBin)
{
    HWND p = st->panels[PANEL_QUIZ];
    ApiQuizOutcome o = apiQuizSubmit(st->ctx, st->lastQuizItem, chosenBin);
    wchar_t *msg = utf8ToWide(o.msg);
    wchar_t *guide = utf8ToWide(o.guide);
    wchar_t *answer = utf8ToWide(binName(o.correct_bin));
    wchar_t buf[1024];
    int i;

    swprintf(buf, 1024, L"%ls\r\n标准答案：%ls（%d）\r\n投放指引：%ls\r\n今日累计得分：%d/%d    总积分：%d",
             msg ? msg : L"", answer ? answer : L"", o.correct_bin,
             guide ? guide : L"", o.today_points, DAILY_POINT_LIMIT, o.total_points);
    setStaticWide(GetDlgItem(p, ID_ST_FEEDBACK), buf);
    swprintf(buf, 256, L"今日累计得分：%d/%d    总积分：%d",
             o.today_points, DAILY_POINT_LIMIT, o.total_points);
    setStaticWide(GetDlgItem(p, ID_ST_QSTATUS), buf);

    free(msg);
    free(guide);
    free(answer);
    for (i = ID_BTN_BIN0; i <= ID_BTN_BIN3; i++) {
        EnableWindow(GetDlgItem(p, i), FALSE);
    }
    EnableWindow(GetDlgItem(p, ID_BTN_NEXT), TRUE);
}

static void refreshRedeem(UiState *st)
{
    HWND p = st->panels[PANEL_REDEEM];
    User *u = userFind(&st->ctx->users, st->ctx->currentUserId);
    wchar_t buf[128];
    int i;

    {
        wchar_t *uid = utf8ToWide(st->ctx->currentUserId);
        swprintf(buf, 128, L"当前积分：%d（学号 %ls）",
                 u ? u->points : 0, uid ? uid : L"");
        free(uid);
    }
    setStaticWide(GetDlgItem(p, ID_ST_POINTS), buf);

    clearList(GetDlgItem(p, ID_LIST_PRIZES));
    st->prizeCount = apiGetPrizes(st->prizes, 8);
    for (i = 0; i < st->prizeCount; i++) {
        wchar_t *name = utf8ToWide(st->prizes[i].name);
        swprintf(buf, 128, L"%d. %ls    %d 分",
                 st->prizes[i].id, name ? name : L"", st->prizes[i].cost);
        addListWide(GetDlgItem(p, ID_LIST_PRIZES), buf);
        free(name);
    }
    SendMessageW(GetDlgItem(p, ID_LIST_PRIZES), LB_SETCURSEL, 0, 0);
}

static void doRedeem(UiState *st)
{
    HWND p = st->panels[PANEL_REDEEM];
    LRESULT sel = SendMessageW(GetDlgItem(p, ID_LIST_PRIZES), LB_GETCURSEL, 0, 0);
    ApiResult r;
    int newPoints = -1;

    if (sel == LB_ERR || sel < 0 || sel >= st->prizeCount) {
        MessageBoxW(st->hwnd, L"请先选择一个奖品！", L"积分兑换", MB_OK | MB_ICONINFORMATION);
        return;
    }
    r = apiRedeem(st->ctx, st->prizes[sel].id, &newPoints);
    setStaticUtf8(GetDlgItem(p, ID_ST_REDEEMTIP), r.msg);
    if (!r.ok) {
        showMsgUtf8(st->hwnd, r.msg, L"兑换失败", MB_OK | MB_ICONWARNING);
    }
    refreshRedeem(st);
}

static void loadMyRecords(UiState *st)
{
    HWND p = st->panels[PANEL_RANK];
    static char rows[UI_MAX_ROWS][UI_LIST_LEN];
    int attempts, correct, earned, n;
    wchar_t buf[256];

    apiGetMyStats(st->ctx, &attempts, &correct, &earned);
    swprintf(buf, 256, L"答题 %d 次，答对 %d 次，答对率 %.1f%%，累计得分 %d 分",
             attempts, correct,
             attempts > 0 ? (double)correct * 100.0 / attempts : 0.0, earned);
    setStaticWide(GetDlgItem(p, ID_ST_MYSTATS), buf);

    clearList(GetDlgItem(p, ID_LIST_MYREC));
    n = apiGetMyRecords(st->ctx, &rows[0][0], UI_MAX_ROWS, UI_LIST_LEN);
    if (n == 0) {
        addListWide(GetDlgItem(p, ID_LIST_MYREC), L"暂无答题记录。");
    }
}

static void refreshRank(UiState *st)
{
    HWND p = st->panels[PANEL_RANK];
    ApiRankRow rows[10];
    wchar_t buf[128];
    int n, i;

    clearList(GetDlgItem(p, ID_LIST_RANK));
    n = apiGetRanking(st->ctx, rows, 10);
    if (n == 0) {
        addListWide(GetDlgItem(p, ID_LIST_RANK), L"暂无学生用户，排行榜为空。");
    }
    for (i = 0; i < n; i++) {
        wchar_t *id = utf8ToWide(rows[i].id);
        swprintf(buf, 128, L"第 %2d 名    %ls    %d 分", i + 1, id ? id : L"", rows[i].points);
        addListWide(GetDlgItem(p, ID_LIST_RANK), buf);
        free(id);
    }
    ShowWindow(GetDlgItem(p, ID_BTN_MYREC),
               st->ctx->role == ROLE_STUDENT ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(p, ID_ST_MYSTATS),
               st->ctx->role == ROLE_STUDENT ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(p, ID_LIST_MYREC),
               st->ctx->role == ROLE_STUDENT ? SW_SHOW : SW_HIDE);
    if (st->ctx->role == ROLE_STUDENT) {
        loadMyRecords(st);
    }
}

static void refreshAdmin(UiState *st)
{
    HWND p = st->panels[PANEL_ADMIN];
    static ApiQueryRow rows[UI_MAX_ROWS];
    static char buf[API_ROW_LEN];
    wchar_t title[64];
    int n, i;

    n = apiGetGarbageRows(st->ctx, rows, UI_MAX_ROWS);
    clearList(GetDlgItem(p, ID_LIST_GARBAGE));
    for (i = 0; i < n; i++) {
        Garbage tmp;
        strncpy(tmp.name, rows[i].name, NAME_LEN - 1);
        tmp.name[NAME_LEN - 1] = '\0';
        tmp.bin = rows[i].bin;
        strncpy(tmp.guide, rows[i].guide, GUIDE_LEN - 1);
        tmp.guide[GUIDE_LEN - 1] = '\0';
        tmp.points = rows[i].points;
        garbageFormatItem(&tmp, buf, sizeof(buf));
        addListUtf8(GetDlgItem(p, ID_LIST_GARBAGE), buf);
    }
    swprintf(title, 64, L"垃圾库（共 %d 条）", n);
    setStaticWide(GetDlgItem(p, ID_ST_GTITLE), title);
    clearList(GetDlgItem(p, ID_LIST_G_ALL));
    ShowWindow(GetDlgItem(p, ID_LIST_G_ALL), SW_HIDE);
}

static void refreshPanelData(UiState *st, int panel)
{
    if (panel == PANEL_QUERY) {
        refreshQuery(st);
    } else if (panel == PANEL_QUIZ) {
        startQuestion(st);
    } else if (panel == PANEL_REDEEM) {
        refreshRedeem(st);
    } else if (panel == PANEL_RANK) {
        refreshRank(st);
    } else if (panel == PANEL_ADMIN) {
        refreshAdmin(st);
    }
}

/* 平滑缓动（smoothstep）：起步柔和、中段顺畅、收尾自然 */
static int easeSmooth(int x)
{
    long long t;
    if (x < 0) { x = 0; }
    if (x > 1000) { x = 1000; }
    t = x;
    return (int)((t * t * (3000 - 2 * t)) / 1000000);
}

/* 按偏移量摆放新旧两个面板：旧页滑出、新页紧贴滑入，视口始终铺满 */
static void placeSlide(UiState *st, int offset)
{
    int ox = -st->animDir * offset;
    int nx = st->animDir * (PANEL_W - offset);
    HDWP dwp = BeginDeferWindowPos(2);

    if (dwp != NULL) {
        dwp = DeferWindowPos(dwp, st->panels[st->animOld], NULL, ox, 0,
                             PANEL_W, PANEL_H, SWP_NOZORDER | SWP_NOACTIVATE);
        if (dwp != NULL) {
            dwp = DeferWindowPos(dwp, st->panels[st->animNew], NULL, nx, 0,
                                 PANEL_W, PANEL_H, SWP_NOZORDER | SWP_NOACTIVATE);
        }
        if (dwp != NULL) {
            EndDeferWindowPos(dwp);
        }
    }
}

static void finishAnimation(UiState *st)
{
    int i;
    KillTimer(st->hwnd, ANIM_TIMER_ID);
    for (i = 0; i < PANEL_COUNT; i++) {
        MoveWindow(st->panels[i], 0, 0, PANEL_W, PANEL_H, FALSE);
        ShowWindow(st->panels[i], (i == st->animNew) ? SW_SHOW : SW_HIDE);
    }
    st->navX = st->animToNav;
    st->animating = 0;
    InvalidateRect(st->hwnd, NULL, FALSE);
}

/* 动画定时器：时间驱动计算缓出位置，每帧返回消息循环让窗口自然合成上屏 */
static void onAnimTick(UiState *st)
{
    DWORD elapsed = GetTickCount() - st->animStart;
    int progress = (elapsed >= ANIM_DURATION) ? 1000 : (int)(elapsed * 1000 / ANIM_DURATION);
    int eased = easeSmooth(progress);
    int offset = PANEL_W * eased / 1000;
    int nav = st->animToNav;
    RECT band = { 0, 46, WIN_W, 90 };

    if (st->animFromNav >= 0 && st->animToNav >= 0) {
        nav = st->animFromNav + (st->animToNav - st->animFromNav) * eased / 1000;
    }
    st->navX = nav;
    placeSlide(st, offset);
    InvalidateRect(st->hwnd, &band, FALSE);
    if (progress >= 1000) {
        finishAnimation(st);
    }
}

/* 平滑滑动切换：面板在视口中左右滑动，导航指示条同步滑动 */
static void showPanel(UiState *st, int panel)
{
    int old = st->currentPanel;
    int i;

    if (st->animating) {
        return;
    }
    refreshStatus(st);
    updateNav(st);
    if (old == panel || !IsWindowVisible(st->hwnd)) {
        for (i = 0; i < PANEL_COUNT; i++) {
            SetWindowPos(st->panels[i], NULL, 0, 0, PANEL_W, PANEL_H,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            ShowWindow(st->panels[i], (i == panel) ? SW_SHOW : SW_HIDE);
        }
        st->currentPanel = panel;
        st->navX = navIndicatorForPanel(panel);
        refreshPanelData(st, panel);
        InvalidateRect(st->hwnd, NULL, FALSE);
        return;
    }

    st->animating = 1;
    st->hoverId = 0;
    st->animOld = old;
    st->animNew = panel;
    st->animDir = (panel > old) ? 1 : -1;
    st->animStart = GetTickCount();
    st->animFromNav = st->navX;
    st->animToNav = navIndicatorForPanel(panel);
    st->currentPanel = panel;
    refreshPanelData(st, panel);
    refreshStatus(st);
    updateNav(st);

    /* 其他面板收起；旧页停在原位，新页先摆到视口另一侧之外 */
    for (i = 0; i < PANEL_COUNT; i++) {
        if (i != old && i != panel) {
            ShowWindow(st->panels[i], SW_HIDE);
            SetWindowPos(st->panels[i], NULL, 0, 0, PANEL_W, PANEL_H,
                         SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);
        }
    }
    SetWindowPos(st->panels[old], NULL, 0, 0, PANEL_W, PANEL_H,
                 SWP_NOZORDER | SWP_NOACTIVATE);
    ShowWindow(st->panels[old], SW_SHOW);
    SetWindowPos(st->panels[panel], NULL, st->animDir * PANEL_W, 0, PANEL_W, PANEL_H,
                 SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);
    ShowWindow(st->panels[panel], SW_SHOW);
    InvalidateRect(st->panels[panel], NULL, FALSE);
    placeSlide(st, 0);
    {
        RECT band = { 0, 46, WIN_W, 90 };
        InvalidateRect(st->hwnd, &band, FALSE);
    }
    SetTimer(st->hwnd, ANIM_TIMER_ID, ANIM_INTERVAL, NULL);
}

static void doRegister(UiState *st);

/* 切换登录/注册布局：确认密码仅在注册模式出现 */
static void layoutLoginPanel(UiState *st)
{
    HWND p = st->panels[PANEL_LOGIN];
    int reg = st->loginMode;
    int yId = reg ? 182 : 186;
    int yPwd = reg ? 230 : 236;
    int yBtn = reg ? 336 : 302;
    int yTip = reg ? 396 : 364;

    ShowWindow(GetDlgItem(p, ID_ST_CONFIRM), reg ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(p, ID_EDIT_PWD2), reg ? SW_SHOW : SW_HIDE);
    MoveWindow(GetDlgItem(p, ID_ST_ID_LABEL), 220, yId, 100, 28, TRUE);
    MoveWindow(GetDlgItem(p, ID_EDIT_ID), 330, yId - 2, 300, 32, TRUE);
    MoveWindow(GetDlgItem(p, ID_ST_PWD_LABEL), 220, yPwd, 100, 28, TRUE);
    MoveWindow(GetDlgItem(p, ID_EDIT_PWD), 330, yPwd - 2, 300, 32, TRUE);
    MoveWindow(GetDlgItem(p, ID_ST_CONFIRM), 220, 278, 100, 28, TRUE);
    MoveWindow(GetDlgItem(p, ID_EDIT_PWD2), 330, 276, 300, 32, TRUE);
    MoveWindow(GetDlgItem(p, ID_BTN_LOGIN), 330, yBtn, 300, 40, TRUE);
    MoveWindow(GetDlgItem(p, ID_ST_LOGIN_TIP), 160, yTip, 616, 30, TRUE);
    SetWindowTextW(GetDlgItem(p, ID_BTN_LOGIN), reg ? L"注册" : L"登录");
    InvalidateRect(GetDlgItem(p, ID_BTN_MODE_LOGIN), NULL, FALSE);
    InvalidateRect(GetDlgItem(p, ID_BTN_MODE_REG), NULL, FALSE);
    InvalidateRect(p, NULL, TRUE);
}

static void doLogin(UiState *st)
{
    HWND p = st->panels[PANEL_LOGIN];
    char id[MAX_ID], pwd[MAX_PWD], pwd2[MAX_PWD];
    ApiResult r;
    int role = ROLE_GUEST;

    if (st->loginMode) {
        doRegister(st);
        return;
    }

    getEditUtf8(GetDlgItem(p, ID_EDIT_ID), id, sizeof(id));
    getEditUtf8(GetDlgItem(p, ID_EDIT_PWD), pwd, sizeof(pwd));
    getEditUtf8(GetDlgItem(p, ID_EDIT_PWD2), pwd2, sizeof(pwd2));
    r = apiLogin(st->ctx, id, pwd, &role);
    if (!r.ok) {
        setStaticUtf8(GetDlgItem(p, ID_ST_LOGIN_TIP), r.msg);
        showMsgUtf8(st->hwnd, r.msg, L"登录失败", MB_OK | MB_ICONWARNING);
        return;
    }
    SetWindowTextW(GetDlgItem(p, ID_EDIT_PWD), L"");
    SetWindowTextW(GetDlgItem(p, ID_EDIT_PWD2), L"");
    showPanel(st, (role == ROLE_ADMIN) ? PANEL_ADMIN : PANEL_QUIZ);
}

static void doRegister(UiState *st)
{
    HWND p = st->panels[PANEL_LOGIN];
    char id[MAX_ID], pwd[MAX_PWD], pwd2[MAX_PWD];
    ApiResult r;

    getEditUtf8(GetDlgItem(p, ID_EDIT_ID), id, sizeof(id));
    getEditUtf8(GetDlgItem(p, ID_EDIT_PWD), pwd, sizeof(pwd));
    getEditUtf8(GetDlgItem(p, ID_EDIT_PWD2), pwd2, sizeof(pwd2));
    r = apiRegister(st->ctx, id, pwd, pwd2);
    setStaticUtf8(GetDlgItem(p, ID_ST_LOGIN_TIP), r.msg);
    if (r.ok) {
        SetWindowTextW(GetDlgItem(p, ID_EDIT_PWD), L"");
        SetWindowTextW(GetDlgItem(p, ID_EDIT_PWD2), L"");
        st->loginMode = 0;
        layoutLoginPanel(st);
        setStaticUtf8(GetDlgItem(p, ID_ST_LOGIN_TIP), r.msg);
    } else {
        showMsgUtf8(st->hwnd, r.msg, L"用户注册", MB_OK | MB_ICONWARNING);
    }
}

static void adminReadFields(UiState *st, char *name, int size,
                            char *guide, int guideSize, int *bin, int *points)
{
    HWND p = st->panels[PANEL_ADMIN];
    char ptsBuf[32];
    int sel;

    getEditUtf8(GetDlgItem(p, ID_EDIT_G_NAME), name, size);
    if (guide != NULL && guideSize > 0) {
        getEditUtf8(GetDlgItem(p, ID_EDIT_G_GUIDE), guide, guideSize);
    }
    sel = (int)SendMessageW(GetDlgItem(p, ID_COMBO_G_BIN), CB_GETCURSEL, 0, 0);
    if (bin != NULL) {
        *bin = (sel < 0) ? 0 : sel;
    }
    getEditUtf8(GetDlgItem(p, ID_EDIT_G_PTS), ptsBuf, sizeof(ptsBuf));
    if (points != NULL) {
        *points = atoi(ptsBuf);
    }
}

static void adminNotice(UiState *st, const ApiResult *r)
{
    setStaticUtf8(GetDlgItem(st->panels[PANEL_ADMIN], ID_ST_ADMINTIP), r->msg);
    refreshAdmin(st);
    if (!r->ok) {
        showMsgUtf8(st->hwnd, r->msg, L"操作失败", MB_OK | MB_ICONWARNING);
    }
}

static void doAdminDelete(UiState *st)
{
    char name[NAME_LEN];
    ApiResult r;
    wchar_t *wName;
    wchar_t confirmText[256];

    adminReadFields(st, name, sizeof(name), NULL, 0, NULL, NULL);
    if (name[0] == '\0') {
        MessageBoxW(st->hwnd, L"请先在列表中选中或输入物品名！", L"删除条目", MB_OK | MB_ICONINFORMATION);
        return;
    }
    wName = utf8ToWide(name);
    swprintf(confirmText, 256, L"确认删除「%ls」吗？\r\n删除后将立即保存到 garbage.dat。",
             wName ? wName : L"");
    free(wName);
    if (MessageBoxW(st->hwnd, confirmText, L"二次确认", MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return;
    }
    r = apiGarbageDelete(st->ctx, name);
    adminNotice(st, &r);
}

static void doAdminShowAll(UiState *st)
{
    HWND p = st->panels[PANEL_ADMIN];
    static char rows[UI_MAX_ROWS][UI_LIST_LEN];
    int n, i;

    clearList(GetDlgItem(p, ID_LIST_G_ALL));
    addListWide(GetDlgItem(p, ID_LIST_G_ALL), L"--- 全部学生用户 ---");
    n = apiGetAllUsers(st->ctx, &rows[0][0], UI_MAX_ROWS, UI_LIST_LEN);
    for (i = 0; i < n; i++) {
        addListUtf8(GetDlgItem(p, ID_LIST_G_ALL), rows[0] + (size_t)i * UI_LIST_LEN);
    }
    addListWide(GetDlgItem(p, ID_LIST_G_ALL), L"--- 全部答题流水（最新在前）---");
    n = apiGetAllQuizRecords(st->ctx, &rows[0][0], UI_MAX_ROWS, UI_LIST_LEN);
    for (i = 0; i < n; i++) {
        addListUtf8(GetDlgItem(p, ID_LIST_G_ALL), rows[0] + (size_t)i * UI_LIST_LEN);
    }
    addListWide(GetDlgItem(p, ID_LIST_G_ALL), L"--- 全部兑换流水（最新在前）---");
    n = apiGetAllRedeemRecords(st->ctx, &rows[0][0], UI_MAX_ROWS, UI_LIST_LEN);
    for (i = 0; i < n; i++) {
        addListUtf8(GetDlgItem(p, ID_LIST_G_ALL), rows[0] + (size_t)i * UI_LIST_LEN);
    }
    ShowWindow(GetDlgItem(p, ID_LIST_G_ALL), SW_SHOW);
}

static void doAdminRestore(UiState *st)
{
    int ret = MessageBoxW(st->hwnd,
                          L"此操作将把当前 4 个数据文件备份为 .bak，\r\n"
                          L"然后恢复 30 条预置垃圾并清空用户与流水。确认继续？",
                          L"恢复初始数据 · 二次确认", MB_YESNO | MB_ICONWARNING);
    if (ret != IDYES) {
        return;
    }
    ApiResult r = apiRestoreData(st->ctx);
    showMsgUtf8(st->hwnd, r.msg, L"恢复初始数据",
                MB_OK | (r.ok ? MB_ICONINFORMATION : MB_ICONWARNING));
    showPanel(st, PANEL_LOGIN);
}

static void onGarbageListSelect(UiState *st)
{
    HWND p = st->panels[PANEL_ADMIN];
    LRESULT sel = SendMessageW(GetDlgItem(p, ID_LIST_GARBAGE), LB_GETCURSEL, 0, 0);
    ApiQueryRow rows[UI_MAX_ROWS];
    int n = apiGetGarbageRows(st->ctx, rows, UI_MAX_ROWS);
    wchar_t *wName;
    wchar_t *wGuide;
    wchar_t buf[32];

    if (sel == LB_ERR || sel < 0 || sel >= n) {
        return;
    }
    wName = utf8ToWide(rows[sel].name);
    wGuide = utf8ToWide(rows[sel].guide);
    SetWindowTextW(GetDlgItem(p, ID_EDIT_G_NAME), wName ? wName : L"");
    SetWindowTextW(GetDlgItem(p, ID_EDIT_G_GUIDE), wGuide ? wGuide : L"");
    SendMessageW(GetDlgItem(p, ID_COMBO_G_BIN), CB_SETCURSEL, rows[sel].bin, 0);
    swprintf(buf, 32, L"%d", rows[sel].points);
    SetWindowTextW(GetDlgItem(p, ID_EDIT_G_PTS), buf);
    free(wName);
    free(wGuide);
}

/* 按控件 ID 返回按钮主题色 */
static COLORREF buttonColor(UiState *st, int id, int state)
{
    COLORREF base = CLR_PRIMARY;
    if (id == ID_BTN_BIN0) {
        base = CLR_BLUE;
    } else if (id == ID_BTN_BIN1) {
        base = CLR_RED;
    } else if (id == ID_BTN_BIN2) {
        base = CLR_GREEN;
    } else if (id == ID_BTN_BIN3) {
        base = CLR_GRAY;
    } else if (id == ID_BTN_G_DEL || id == ID_BTN_G_RESTORE) {
        base = CLR_RED;
    } else if (id == ID_BTN_MODE_LOGIN) {
        base = (st->loginMode == 0) ? CLR_NAV_ACT : CLR_INFO;
    } else if (id == ID_BTN_MODE_REG) {
        base = (st->loginMode == 1) ? CLR_NAV_ACT : CLR_INFO;
    } else if (id == ID_BTN_LOGOUT || id == ID_BTN_EXIT) {
        base = CLR_NAV_ACT;
    } else if (id >= ID_NAV_QUERY && id <= ID_NAV_ADMIN) {
        int panel = -1;
        if (id == ID_NAV_QUERY)      { panel = PANEL_QUERY; }
        else if (id == ID_NAV_QUIZ)  { panel = PANEL_QUIZ; }
        else if (id == ID_NAV_REDEEM){ panel = PANEL_REDEEM; }
        else if (id == ID_NAV_RANK)  { panel = PANEL_RANK; }
        else if (id == ID_NAV_ADMIN) { panel = PANEL_ADMIN; }
        base = (st->currentPanel == panel) ? CLR_NAV_ACT : CLR_NAV;
    }
    if (state & ODS_DISABLED) {
        return CLR_DISABLED;
    }
    if (state & ODS_SELECTED) {
        return RGB(GetRValue(base) * 3 / 4,
                   GetGValue(base) * 3 / 4,
                   GetBValue(base) * 3 / 4);
    }
    if (id == st->hoverId && id != ID_BTN_MODE_LOGIN && id != ID_BTN_MODE_REG) {
        base = lighten(base, 28);
    }
    return base;
}

static void drawButton(UiState *st, DRAWITEMSTRUCT *di)
{
    COLORREF fill = buttonColor(st, di->CtlID, di->itemState);
    HBRUSH br = CreateSolidBrush(fill);
    HGDIOBJ oldPen = SelectObject(di->hDC, GetStockObject(NULL_PEN));
    HGDIOBJ oldBr = SelectObject(di->hDC, br);
    RECT rc = di->rcItem;
    wchar_t text[128];
    int darkText = (di->CtlID == ID_BTN_MODE_LOGIN && st->loginMode != 0) ||
                   (di->CtlID == ID_BTN_MODE_REG && st->loginMode != 1);

    RoundRect(di->hDC, rc.left, rc.top, rc.right, rc.bottom, 12, 12);
    SelectObject(di->hDC, oldBr);
    SelectObject(di->hDC, oldPen);
    DeleteObject(br);

    GetWindowTextW(di->hwndItem, text, 128);
    SetBkMode(di->hDC, TRANSPARENT);
    SetTextColor(di->hDC, (di->itemState & ODS_DISABLED) ? CLR_GRAY :
                          (darkText ? CLR_NAV_ACT : CLR_WHITE));
    DrawTextW(di->hDC, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    if (di->itemState & ODS_FOCUS) {
        DrawFocusRect(di->hDC, &rc);
    }
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    UiState *st = (UiState *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    (void)lParam;

    switch (msg) {
    case WM_CREATE: {
        CREATESTRUCTW *cs = (CREATESTRUCTW *)lParam;
        st = (UiState *)cs->lpCreateParams;
        st->hwnd = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)st);
        buildControls(st);
        layoutLoginPanel(st);
        showPanel(st, PANEL_LOGIN);
        SetTimer(hwnd, TIMER_ID, TIMER_MS, NULL);
        return 0;
    }
    case WM_ERASEBKGND: {
        HDC dc = (HDC)wParam;
        RECT rc;
        GetClientRect(hwnd, &rc);
        fillGradient(st, dc, 0, 0, rc.right, rc.bottom,
                     RGB(240, 246, 251), RGB(218, 230, 243), GRADIENT_FILL_RECT_V);
        rc.bottom = 46;
        fillGradient(st, dc, 0, 0, WIN_W, 46,
                     RGB(22, 56, 94), RGB(58, 132, 198), GRADIENT_FILL_RECT_H);
        if (st != NULL) {
            int x;
            /* 顶部横幅柔和流光 */
            for (x = st->shimmerPos - 180; x < st->shimmerPos + 180; x += 12) {
                int dist = x - st->shimmerPos;
                int idx = (255 - (abs(dist) * 255 / 180)) / 8;
                RECT s = { x, 0, x + 12, 46 };
                if (idx < 0) { idx = 0; }
                if (idx > 31) { idx = 31; }
                if (s.left < 0) { s.left = 0; }
                if (s.right > WIN_W) { s.right = WIN_W; }
                if (s.left < s.right) {
                    FillRect(dc, &s, st->brShimmer[idx]);
                }
            }
            /* 状态栏呼吸指示点 */
            {
                int wave = (st->pulsePhase <= 20) ? st->pulsePhase : 40 - st->pulsePhase;
                HBRUSH dot = CreateSolidBrush(blendColor(CLR_GREEN, CLR_WHITE, wave * 6));
                RECT d = { 394, 20, 404, 30 };
                FillRect(dc, &d, dot);
                DeleteObject(dot);
            }
        }
        rc.top = 46;
        rc.bottom = 88;
        fillGradient(st, dc, 0, 46, WIN_W, 42,
                     RGB(56, 130, 196), RGB(34, 92, 150), GRADIENT_FILL_RECT_V);
        if (st != NULL && st->navX >= 0) {
            RECT bar = { st->navX, 84, st->navX + 140, 88 };
            FillRect(dc, &bar, st->brAccent);
        }
        return 1;
    }
    case WM_TIMER:
        if (st != NULL && wParam == TIMER_ID) {
            st->shimmerPos = (st->shimmerPos + 9) % (WIN_W + 360);
            st->pulsePhase = (st->pulsePhase + 1) % 40;
            if (st->highlightFrames > 0) {
                st->highlightFrames--;
                InvalidateRect(GetDlgItem(st->panels[PANEL_QUIZ], ID_ST_QUEST), NULL, FALSE);
            }
            InvalidateRect(st->hwnd, NULL, FALSE);
        } else if (st != NULL && wParam == ANIM_TIMER_ID) {
            if (st->animating) {
                onAnimTick(st);
            }
        }
        return 0;
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wParam;
        if (st == NULL) {
            return (LRESULT)(COLOR_WINDOW + 1);
        }
        int id = GetDlgCtrlID((HWND)lParam);
        SetBkMode(dc, TRANSPARENT);
        if (id == ID_ST_TITLE || id == ID_ST_STATUS) {
            SetTextColor(dc, CLR_WHITE);
            return (LRESULT)st->brBanner;
        }
        if (id == ID_ST_HEADER) {
            SetTextColor(dc, CLR_NAV_ACT);
        } else if (id == ID_ST_HINT) {
            SetTextColor(dc, CLR_GRAY);
        } else {
            SetTextColor(dc, CLR_TEXT);
        }
        if (id == ID_ST_QUEST && st->highlightFrames > 0) {
            SetDCBrushColor(dc, blendColor(CLR_INFO, RGB(198, 226, 255),
                                           st->highlightFrames * 255 / 12));
            return (LRESULT)GetStockObject(DC_BRUSH);
        }
        if (id == ID_ST_FEEDBACK || id == ID_ST_QUEST || id == ID_ST_QSTATUS ||
            id == ID_ST_QUERY_TIP || id == ID_ST_MYSTATS) {
            return (LRESULT)st->brInfo;
        }
        if (id == ID_ST_REDEEMTIP || id == ID_ST_ADMINTIP || id == ID_ST_LOGIN_TIP) {
            return (LRESULT)st->brWarn;
        }
        return (LRESULT)st->brWhite;
    }
    case WM_CTLCOLORLISTBOX: {
        HDC dc = (HDC)wParam;
        if (st == NULL) {
            return (LRESULT)(COLOR_WINDOW + 1);
        }
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, CLR_TEXT);
        SetBkColor(dc, CLR_WHITE);
        return (LRESULT)st->brWhite;
    }
    case WM_DRAWITEM:
        if (st != NULL) {
            drawButton(st, (DRAWITEMSTRUCT *)lParam);
        }
        return TRUE;
    case WM_MOUSEMOVE:
        if (st != NULL && !st->animating) {
            updateHover(st, hwnd);
        }
        return 0;
    case WM_COMMAND:
        if (st == NULL) {
            return 0;
        }
        if (st->animating && LOWORD(wParam) != ID_BTN_EXIT) {
            return 0;
        }
        switch (LOWORD(wParam)) {
        case ID_BTN_MODE_LOGIN:
            st->loginMode = 0;
            layoutLoginPanel(st);
            break;
        case ID_BTN_MODE_REG:
            st->loginMode = 1;
            layoutLoginPanel(st);
            break;
        case ID_BTN_EXIT:
            DestroyWindow(hwnd);
            break;
        case ID_BTN_LOGOUT:
            apiLogout(st->ctx);
            showPanel(st, PANEL_LOGIN);
            break;
        case ID_NAV_QUERY:  showPanel(st, PANEL_QUERY); break;
        case ID_NAV_QUIZ:   showPanel(st, PANEL_QUIZ); break;
        case ID_NAV_REDEEM: showPanel(st, PANEL_REDEEM); break;
        case ID_NAV_RANK:   showPanel(st, PANEL_RANK); break;
        case ID_NAV_ADMIN:  showPanel(st, PANEL_ADMIN); break;
        case ID_BTN_LOGIN:    doLogin(st); break;
        case ID_BTN_QUERY:    refreshQuery(st); break;
        case ID_BTN_BIN0: submitAnswer(st, 0); break;
        case ID_BTN_BIN1: submitAnswer(st, 1); break;
        case ID_BTN_BIN2: submitAnswer(st, 2); break;
        case ID_BTN_BIN3: submitAnswer(st, 3); break;
        case ID_BTN_NEXT: startQuestion(st); break;
        case ID_BTN_REDEEM: doRedeem(st); break;
        case ID_BTN_MYREC: loadMyRecords(st); break;
        case ID_BTN_G_ADD: {
            char name[NAME_LEN], guide[GUIDE_LEN];
            int bin, points;
            ApiResult r;
            adminReadFields(st, name, sizeof(name), guide, sizeof(guide), &bin, &points);
            r = apiGarbageAdd(st->ctx, name, bin, guide, points);
            adminNotice(st, &r);
            break;
        }
        case ID_BTN_G_MOD: {
            char name[NAME_LEN], guide[GUIDE_LEN];
            int bin, points;
            ApiResult r;
            adminReadFields(st, name, sizeof(name), guide, sizeof(guide), &bin, &points);
            r = apiGarbageModify(st->ctx, name, bin, guide, points);
            adminNotice(st, &r);
            break;
        }
        case ID_BTN_G_DEL:   doAdminDelete(st); break;
        case ID_BTN_G_ALL:   doAdminShowAll(st); break;
        case ID_BTN_G_RESTORE: doAdminRestore(st); break;
        case ID_LIST_GARBAGE:
            if (HIWORD(wParam) == LBN_SELCHANGE) {
                onGarbageListSelect(st);
            }
            break;
        default:
            break;
        }
        return 0;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        KillTimer(hwnd, TIMER_ID);
        KillTimer(hwnd, ANIM_TIMER_ID);
        if (st != NULL) {
            int i;
            for (i = 0; i < 32; i++) {
                if (st->brShimmer[i]) { DeleteObject(st->brShimmer[i]); }
            }
            if (st->brAccent) { DeleteObject(st->brAccent); }
            if (st->hMsimg) { FreeLibrary(st->hMsimg); }
            if (st->hFont) { DeleteObject(st->hFont); }
            if (st->hFontTitle) { DeleteObject(st->hFontTitle); }
            if (st->hFontBold) { DeleteObject(st->hFontBold); }
            if (st->brBanner) { DeleteObject(st->brBanner); }
            if (st->brNav) { DeleteObject(st->brNav); }
            if (st->brBody) { DeleteObject(st->brBody); }
            if (st->brWhite) { DeleteObject(st->brWhite); }
            if (st->brInfo) { DeleteObject(st->brInfo); }
            if (st->brWarn) { DeleteObject(st->brWarn); }
        }
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int uiRun(HINSTANCE hInstance, int nCmdShow)
{
    AppContext ctx;
    UiState st;
    WNDCLASSEXW wc;
    HWND hwnd;
    MSG msg;
    RECT rect = {0, 0, WIN_W, WIN_H};

    memset(&st, 0, sizeof(st));
    st.hInst = hInstance;
    st.ctx = &ctx;
    st.navX = -1;
    st.loginMode = 0;
    apiInit(&ctx);

    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"CampusGarbageUI";
    if (RegisterClassExW(&wc) == 0) {
        apiDestroy(&ctx);
        return 1;
    }

    st.hFont = CreateFontW(-16, 0, 0, 0, FW_NORMAL, 0, 0, 0,
                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"微软雅黑");
    st.hFontTitle = CreateFontW(-22, 0, 0, 0, FW_BOLD, 0, 0, 0,
                                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"微软雅黑");
    st.hFontBold = CreateFontW(-16, 0, 0, 0, FW_BOLD, 0, 0, 0,
                               DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                               DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"微软雅黑");
    st.brBanner = CreateSolidBrush(CLR_BANNER);
    st.brNav = CreateSolidBrush(CLR_NAV);
    st.brBody = CreateSolidBrush(CLR_BODY);
    st.brWhite = CreateSolidBrush(CLR_WHITE);
    st.brInfo = CreateSolidBrush(CLR_INFO);
    st.brWarn = CreateSolidBrush(CLR_WARN);
    st.brAccent = CreateSolidBrush(RGB(255, 192, 0));
    {
        int i;
        for (i = 0; i < 32; i++) {
            st.brShimmer[i] = CreateSolidBrush(
                blendColor(CLR_BANNER, RGB(96, 165, 250), i * 8));
        }
    }
    st.hMsimg = LoadLibraryW(L"msimg32.dll");
    if (st.hMsimg != NULL) {
        st.pfnGradientFill = (BOOL (WINAPI *)(HDC, PTRIVERTEX, ULONG,
                                              PVOID, ULONG, ULONG))
                             (void *)GetProcAddress(st.hMsimg, "GradientFill");
    }
    AdjustWindowRect(&rect, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
    hwnd = CreateWindowExW(WS_EX_COMPOSITED, L"CampusGarbageUI", L"校园垃圾分类查询与积分系统",
                           WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX |
                           WS_CLIPCHILDREN,
                           CW_USEDEFAULT, CW_USEDEFAULT,
                           rect.right - rect.left, rect.bottom - rect.top,
                           NULL, NULL, hInstance, &st);
    if (hwnd == NULL) {
        apiDestroy(&ctx);
        return 1;
    }
    st.hwnd = hwnd;
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    apiDestroy(&ctx);
    return (int)msg.wParam;
}
