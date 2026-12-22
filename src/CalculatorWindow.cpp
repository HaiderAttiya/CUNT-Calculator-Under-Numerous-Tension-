#include "CalculatorWindow.h"

#include <commctrl.h>
#include <shellscalingapi.h>
#include <wingdi.h>

#include <algorithm>
#include <cmath>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "Shcore.lib")

namespace calc {
namespace {

constexpr int kGridCols = 5;

COLORREF lighten(COLORREF c, int amount) {
    return RGB(std::min(255, static_cast<int>(GetRValue(c)) + amount),
               std::min(255, static_cast<int>(GetGValue(c)) + amount),
               std::min(255, static_cast<int>(GetBValue(c)) + amount));
}
COLORREF darken(COLORREF c, int amount) {
    return RGB(std::max(0, static_cast<int>(GetRValue(c)) - amount),
               std::max(0, static_cast<int>(GetGValue(c)) - amount),
               std::max(0, static_cast<int>(GetBValue(c)) - amount));
}

}  // namespace

CalculatorWindow::CalculatorWindow(HINSTANCE instance) : instance_(instance) {
    scheme_ = Theme::dark();
    buildDefs();

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance_;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"ScientificCalculator";
    RegisterClassExW(&wc);

    dpi_ = GetDpiForWindow(GetDesktopWindow());
    if (dpi_ == 0) dpi_ = 96;
    int w = MulDiv(380, static_cast<int>(dpi_), 96);
    int h = MulDiv(600, static_cast<int>(dpi_), 96);
    hwnd_ = CreateWindowExW(WS_EX_APPWINDOW, L"ScientificCalculator", L"Calculator",
                            WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                            CW_USEDEFAULT, CW_USEDEFAULT, w, h, nullptr, nullptr,
                            instance_, this);
}

CalculatorWindow::~CalculatorWindow() {
    destroyGridButtons();
    if (displayFont_) DeleteObject(displayFont_);
    if (buttonFont_) DeleteObject(buttonFont_);
    if (previewFont_) DeleteObject(previewFont_);
    if (editBrush_) DeleteObject(editBrush_);
    if (toolbarBrush_) DeleteObject(toolbarBrush_);
}

LRESULT CALLBACK CalculatorWindow::windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCT*>(lParam);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                          reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    }
    auto* self = reinterpret_cast<CalculatorWindow*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (self) {
        self->hwnd_ = hwnd;  // hwnd_ is null until CreateWindowExW returns; set it early
        return self->handleMessage(msg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT CalculatorWindow::handleMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            createControls();
            createToolbar();
            applyTheme();
            layoutGrid();
            break;
        case WM_DPICHANGED: {
            dpi_ = HIWORD(wParam);
            if (dpi_ == 0) dpi_ = 96;
            RECT* suggested = reinterpret_cast<RECT*>(lParam);
            SetWindowPos(hwnd_, nullptr, suggested->left, suggested->top,
                         suggested->right - suggested->left,
                         suggested->bottom - suggested->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            rebuildFonts();
            layoutGrid();
            break;
        }
        case WM_SIZE:
            layoutGrid();
            break;
        case WM_DRAWITEM:
            drawButton(*reinterpret_cast<DRAWITEMSTRUCT*>(lParam));
            return TRUE;
        case WM_COMMAND:
            if (HIWORD(wParam) == BN_CLICKED) {
                int id = LOWORD(wParam);
                if (id >= 100 && id < 110) {
                    onToolbarButton(id - 100);
                } else if (id >= 200) {
                    int index = id - 200;
                    if (index >= 0 && index < static_cast<int>(gridDefs_.size())) {
                        const ButtonDef& def = gridDefs_[static_cast<std::size_t>(index)];
                        if (!def.insert.empty()) insertText(def.insert);
                        else if (def.action == Action::Clear) clearDisplay();
                        else if (def.action == Action::Backspace) backspace();
                        else if (def.action == Action::Evaluate) evaluate();
                        else if (def.action == Action::Negate) negate();
                        else if (def.action == Action::Ans && hasLastResult_) insertText(lastResultText_);
                    }
                }
            } else if (HIWORD(wParam) == EN_CHANGE && reinterpret_cast<HWND>(lParam) == edit_) {
                updatePreview();
            } else if (HIWORD(wParam) == LBN_DBLCLK && reinterpret_cast<HWND>(lParam) == historyList_) {
                int sel = static_cast<int>(SendMessageW(historyList_, LB_GETCURSEL, 0, 0));
                if (sel >= 0 && sel < static_cast<int>(history_.entries().size())) {
                    SetWindowTextW(edit_, toWide(history_.entries()[static_cast<std::size_t>(sel)].first).c_str());
                    updatePreview();
                }
            }
            break;
        case WM_KEYDOWN:
            if (wParam == VK_ESCAPE) clearDisplay();
            break;
        case WM_ERASEBKGND: {
            HBRUSH brush = CreateSolidBrush(scheme_.windowBg);
            RECT rc;
            GetClientRect(hwnd_, &rc);
            FillRect(reinterpret_cast<HDC>(wParam), &rc, brush);
            DeleteObject(brush);
            return 1;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            break;
        default:
            return DefWindowProcW(hwnd_, msg, wParam, lParam);
    }
    return 0;
}

void CalculatorWindow::buildDefs() {
    defs_.clear();
    auto add = [&](const wchar_t* label, const std::string& insert, Action action,
                   Kind kind, bool sci = false) {
        defs_.push_back({label, insert, action, kind, sci});
    };
    // Row: C  ⌫  (  )  ±
    add(L"C", "", Action::Clear, Kind::Function);
    add(L"\u232B", "", Action::Backspace, Kind::Function);
    add(L"(", "(", Action::None, Kind::Function);
    add(L")", ")", Action::None, Kind::Function);
    add(L"\u00B1", "", Action::Negate, Kind::Function);
    // Row: 7 8 9 ÷ √
    add(L"7", "7", Action::None, Kind::Digit);
    add(L"8", "8", Action::None, Kind::Digit);
    add(L"9", "9", Action::None, Kind::Digit);
    add(L"\u00F7", "/", Action::None, Kind::Operator);
    add(L"\u221A", "sqrt(", Action::None, Kind::Function);
    // Row: 4 5 6 × xʸ
    add(L"4", "4", Action::None, Kind::Digit);
    add(L"5", "5", Action::None, Kind::Digit);
    add(L"6", "6", Action::None, Kind::Digit);
    add(L"\u00D7", "*", Action::None, Kind::Operator);
    add(L"x\u02B8", "^", Action::None, Kind::Function);
    // Row: 1 2 3 − %
    add(L"1", "1", Action::None, Kind::Digit);
    add(L"2", "2", Action::None, Kind::Digit);
    add(L"3", "3", Action::None, Kind::Digit);
    add(L"\u2212", "-", Action::None, Kind::Operator);
    add(L"%", "%", Action::None, Kind::Function);
    // Row: . 0 = + Ans
    add(L".", ".", Action::None, Kind::Digit);
    add(L"0", "0", Action::None, Kind::Digit);
    add(L"=", "", Action::Evaluate, Kind::Equals);
    add(L"+", "+", Action::None, Kind::Operator);
    add(L"Ans", "", Action::Ans, Kind::Function);
    // Scientific extras (shown when Sci is on, appended after core grid)
    add(L"sin(", "sin(", Action::None, Kind::Function, true);
    add(L"cos(", "cos(", Action::None, Kind::Function, true);
    add(L"tan(", "tan(", Action::None, Kind::Function, true);
    add(L"asin(", "asin(", Action::None, Kind::Function, true);
    add(L"acos(", "acos(", Action::None, Kind::Function, true);
    add(L"atan(", "atan(", Action::None, Kind::Function, true);
    add(L"ln(", "ln(", Action::None, Kind::Function, true);
    add(L"log(", "log(", Action::None, Kind::Function, true);
    add(L"\u03C0", "pi", Action::None, Kind::Function, true);
    add(L"e", "e", Action::None, Kind::Function, true);
    add(L"x\u00B2", "^2", Action::None, Kind::Function, true);
    add(L"!", "!", Action::None, Kind::Function, true);
    add(L"1/x", "1/(", Action::None, Kind::Function, true);
    add(L"exp(", "exp(", Action::None, Kind::Function, true);
    add(L"abs(", "abs(", Action::None, Kind::Function, true);
    add(L"floor(", "floor(", Action::None, Kind::Function, true);
    add(L"ceil(", "ceil(", Action::None, Kind::Function, true);
    add(L"round(", "round(", Action::None, Kind::Function, true);
    add(L"sinh(", "sinh(", Action::None, Kind::Function, true);
    add(L"cosh(", "cosh(", Action::None, Kind::Function, true);
    add(L"tanh(", "tanh(", Action::None, Kind::Function, true);
    add(L"asinh(", "asinh(", Action::None, Kind::Function, true);
    add(L"acosh(", "acosh(", Action::None, Kind::Function, true);
    add(L"atanh(", "atanh(", Action::None, Kind::Function, true);
    add(L"cbrt(", "cbrt(", Action::None, Kind::Function, true);
    add(L"tau", "tau", Action::None, Kind::Function, true);
    add(L"phi", "phi", Action::None, Kind::Function, true);
}

void CalculatorWindow::createControls() {
    int margin = MulDiv(10, static_cast<int>(dpi_), 96);
    int displayH = MulDiv(64, static_cast<int>(dpi_), 96);
    int previewH = MulDiv(24, static_cast<int>(dpi_), 96);
    RECT rc;
    GetClientRect(hwnd_, &rc);
    int width = rc.right - rc.left;

    edit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL |
                                ES_MULTILINE | ES_RIGHT,
                            margin, margin, width - 2 * margin, displayH,
                            hwnd_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(1)),
                            instance_, nullptr);
    preview_ = CreateWindowExW(0, L"STATIC", L"",
                               WS_CHILD | WS_VISIBLE | SS_LEFT,
                               margin, margin + displayH + 4, width - 2 * margin, previewH,
                               hwnd_, nullptr, instance_, nullptr);
    historyList_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                                   WS_CHILD | WS_VISIBLE | LBS_NOTIFY | WS_VSCROLL,
                                   margin, margin + displayH + previewH + 8, width - 2 * margin,
                                   MulDiv(140, static_cast<int>(dpi_), 96),
                                   hwnd_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(2)),
                                   instance_, nullptr);
    ShowWindow(historyList_, SW_HIDE);
}

void CalculatorWindow::createToolbar() {
    const wchar_t* labels[] = {L"MC", L"MR", L"M+", L"M-", L"MS",
                               L"DEG", L"History", L"Sci", L"Theme", L"Ans"};
    for (int i = 0; i < 10; ++i) {
        toolbarButtons_[i] = CreateWindowExW(0, L"BUTTON", labels[i],
                                             WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
                                             0, 0, 0, 0, hwnd_,
                                             reinterpret_cast<HMENU>(static_cast<INT_PTR>(100 + i)),
                                             instance_, nullptr);
    }
}

void CalculatorWindow::rebuildFonts() {
    if (displayFont_) DeleteObject(displayFont_);
    if (buttonFont_) DeleteObject(buttonFont_);
    if (previewFont_) DeleteObject(previewFont_);
    int scale = static_cast<int>(dpi_);
    displayFont_ = CreateFontW(-MulDiv(28, scale, 96), 0, 0, 0, FW_SEMIBOLD,
                               FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                               CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                               VARIABLE_PITCH, L"Segoe UI");
    buttonFont_ = CreateFontW(-MulDiv(15, scale, 96), 0, 0, 0, FW_NORMAL,
                              FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                              CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                              VARIABLE_PITCH, L"Segoe UI");
    previewFont_ = CreateFontW(-MulDiv(12, scale, 96), 0, 0, 0, FW_NORMAL,
                               FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                               CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                               VARIABLE_PITCH, L"Consolas");
    if (edit_) SendMessageW(edit_, WM_SETFONT, reinterpret_cast<WPARAM>(displayFont_), TRUE);
    if (preview_) SendMessageW(preview_, WM_SETFONT, reinterpret_cast<WPARAM>(previewFont_), TRUE);
}

void CalculatorWindow::destroyGridButtons() {
    for (HWND h : gridButtons_) if (h) DestroyWindow(h);
    gridButtons_.clear();
    gridDefs_.clear();
}

void CalculatorWindow::layoutGrid() {
    if (!hwnd_) return;
    RECT rc;
    GetClientRect(hwnd_, &rc);
    int width = rc.right - rc.left;
    int height = rc.bottom - rc.top;
    int margin = MulDiv(10, static_cast<int>(dpi_), 96);
    int gap = MulDiv(4, static_cast<int>(dpi_), 96);
    int displayH = MulDiv(64, static_cast<int>(dpi_), 96);
    int previewH = MulDiv(24, static_cast<int>(dpi_), 96);

    int toolbarY = margin + displayH + previewH + MulDiv(8, static_cast<int>(dpi_), 96);
    int toolbarH = MulDiv(30, static_cast<int>(dpi_), 96);
    int historyH = MulDiv(140, static_cast<int>(dpi_), 96);
    int gridY = toolbarY + toolbarH + gap + (historyVisible_ ? historyH + gap : 0);

    int toolbarW = width - 2 * margin;
    int tw = (toolbarW - gap * 9) / 10;
    for (int i = 0; i < 10; ++i) {
        if (toolbarButtons_[i]) {
            MoveWindow(toolbarButtons_[i], margin + i * (tw + gap), toolbarY, tw, toolbarH, TRUE);
        }
    }
    if (historyList_) {
        MoveWindow(historyList_, margin, gridY - (historyVisible_ ? historyH + gap : 0),
                   width - 2 * margin, historyH, TRUE);
    }

    std::vector<ButtonDef> visible;
    for (const auto& d : defs_) {
        if (d.scientificOnly && !scientific_) continue;
        visible.push_back(d);
    }
    int needed = static_cast<int>(visible.size());
    int rows = (needed + kGridCols - 1) / kGridCols;
    int availH = height - gridY - margin;
    if (availH < 60) availH = 60;
    int bh = (availH - gap * (rows - 1)) / rows;
    if (bh < 28) bh = 28;
    int bw = (width - 2 * margin - gap * (kGridCols - 1)) / kGridCols;

    destroyGridButtons();
    for (int i = 0; i < needed; ++i) {
        int row = i / kGridCols;
        int col = i % kGridCols;
        const ButtonDef& d = visible[static_cast<std::size_t>(i)];
        HWND btn = CreateWindowExW(0, L"BUTTON", d.label,
                                   WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
                                   margin + col * (bw + gap), gridY + row * (bh + gap),
                                   bw, bh, hwnd_,
                                   reinterpret_cast<HMENU>(static_cast<INT_PTR>(200 + i)),
                                   instance_, nullptr);
        gridButtons_.push_back(btn);
        gridDefs_.push_back(d);
    }
}

void CalculatorWindow::drawButton(DRAWITEMSTRUCT& dis) {
    HDC hdc = dis.hDC;
    RECT rc = dis.rcItem;
    int id = static_cast<int>(static_cast<INT_PTR>(dis.CtlID));
    Kind kind = Kind::Function;
    if (id >= 200 && id < 200 + static_cast<int>(gridDefs_.size())) {
        kind = gridDefs_[static_cast<std::size_t>(id - 200)].kind;
    }
    COLORREF bg = scheme_.buttonFunction;
    COLORREF fg = scheme_.buttonFunctionText;
    switch (kind) {
        case Kind::Digit: bg = scheme_.buttonDigit; fg = scheme_.buttonDigitText; break;
        case Kind::Operator: bg = scheme_.buttonOperator; fg = scheme_.buttonOperatorText; break;
        case Kind::Equals: bg = scheme_.buttonEquals; fg = scheme_.buttonEqualsText; break;
        case Kind::Function: default: break;
    }
    if (dis.itemState & ODS_SELECTED) bg = darken(bg, 20);
    else if (dis.itemState & ODS_FOCUS) bg = lighten(bg, 15);
    if (dis.itemState & ODS_DISABLED) fg = scheme_.secondaryText;

    HPEN pen = CreatePen(PS_SOLID, 1, scheme_.border);
    HBRUSH brush = CreateSolidBrush(bg);
    HBRUSH oldBrush = static_cast<HBRUSH>(SelectObject(hdc, brush));
    HPEN oldPen = static_cast<HPEN>(SelectObject(hdc, pen));
    int radius = MulDiv(8, static_cast<int>(dpi_), 96);
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, radius, radius);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);

    wchar_t text[64]{};
    GetWindowTextW(dis.hwndItem, text, 64);
    HFONT oldFont = static_cast<HFONT>(SelectObject(
        hdc, buttonFont_ ? buttonFont_ : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT))));
    SetTextColor(hdc, fg);
    SetBkMode(hdc, TRANSPARENT);
    DrawTextW(hdc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, oldFont);
}

std::wstring CalculatorWindow::toWide(const std::string& s) {
    std::wstring out;
    out.reserve(s.size());
    for (unsigned char c : s) out.push_back(static_cast<wchar_t>(c));
    return out;
}

std::string CalculatorWindow::fromWide(const std::wstring& w) {
    std::string out;
    out.reserve(w.size());
    for (wchar_t c : w) out.push_back(static_cast<char>(c));
    return out;
}

std::wstring CalculatorWindow::getText(HWND control) {
    int len = GetWindowTextLengthW(control);
    std::wstring out(static_cast<std::size_t>(len), L'\0');
    GetWindowTextW(control, out.data(), len + 1);
    return out;
}

void CalculatorWindow::insertText(const std::string& text) {
    int selStart = 0, selEnd = 0;
    SendMessageW(edit_, EM_GETSEL, reinterpret_cast<WPARAM>(&selStart), reinterpret_cast<LPARAM>(&selEnd));
    std::wstring cur = getText(edit_);
    std::wstring inserted = toWide(text);
    std::wstring newText = cur.substr(0, static_cast<std::size_t>(std::max(0, selStart))) + inserted +
                           cur.substr(static_cast<std::size_t>(std::max(0, selEnd)));
    SetWindowTextW(edit_, newText.c_str());
    int pos = static_cast<int>(std::min<std::size_t>(static_cast<std::size_t>(selStart) + inserted.size(), newText.size()));
    SendMessageW(edit_, EM_SETSEL, pos, pos);
    updatePreview();
}

void CalculatorWindow::backspace() {
    int selStart = 0, selEnd = 0;
    SendMessageW(edit_, EM_GETSEL, reinterpret_cast<WPARAM>(&selStart), reinterpret_cast<LPARAM>(&selEnd));
    if (selStart != selEnd) {
        SendMessageW(edit_, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(L""));
    } else if (selStart > 0) {
        std::wstring cur = getText(edit_);
        if (static_cast<std::size_t>(selStart - 1) < cur.size()) cur.erase(static_cast<std::size_t>(selStart - 1), 1);
        SetWindowTextW(edit_, cur.c_str());
        SendMessageW(edit_, EM_SETSEL, selStart - 1, selStart - 1);
    }
    updatePreview();
}

void CalculatorWindow::negate() {
    std::string cur = fromWide(getText(edit_));
    if (cur.rfind("(-", 0) == 0 && cur.size() >= 3 && cur.back() == ')') {
        SetWindowTextW(edit_, toWide(cur.substr(2, cur.size() - 3)).c_str());
    } else if (!cur.empty()) {
        SetWindowTextW(edit_, toWide("(-" + cur + ")").c_str());
    }
    updatePreview();
}

void CalculatorWindow::clearDisplay() {
    SetWindowTextW(edit_, L"");
    SetWindowTextW(preview_, L"");
}

void CalculatorWindow::evaluate() {
    std::string expr = fromWide(getText(edit_));
    if (expr.empty()) return;
    Value v = engine_.evaluate(expr);
    if (v.isError) {
        SetWindowTextW(preview_, toWide(v.message).c_str());
        return;
    }
    std::string result = CalculatorEngine::formatNumber(v.number);
    history_.add(expr, result);
    lastResultText_ = result;
    hasLastResult_ = true;
    SetWindowTextW(edit_, toWide(result).c_str());
    SetWindowTextW(preview_, toWide(expr + " =").c_str());
    refreshHistoryList();
}

void CalculatorWindow::updatePreview() {
    std::string expr = fromWide(getText(edit_));
    if (expr.empty()) { SetWindowTextW(preview_, L""); return; }
    Value v = engine_.evaluate(expr);
    if (v.isError) SetWindowTextW(preview_, toWide(v.message).c_str());
    else SetWindowTextW(preview_, toWide("= " + CalculatorEngine::formatNumber(v.number)).c_str());
}

void CalculatorWindow::applyTheme() {
    scheme_ = darkTheme_ ? Theme::dark() : Theme::light();
    if (editBrush_) DeleteObject(editBrush_);
    if (toolbarBrush_) DeleteObject(toolbarBrush_);
    editBrush_ = CreateSolidBrush(scheme_.displayBg);
    toolbarBrush_ = CreateSolidBrush(scheme_.windowBg);
    rebuildFonts();
    InvalidateRect(hwnd_, nullptr, TRUE);
    if (edit_) InvalidateRect(edit_, nullptr, TRUE);
}

void CalculatorWindow::setHistoryVisible(bool visible) {
    historyVisible_ = visible;
    if (historyList_) ShowWindow(historyList_, visible ? SW_SHOW : SW_HIDE);
    if (visible) refreshHistoryList();
    layoutGrid();
}

void CalculatorWindow::refreshHistoryList() {
    if (!historyList_) return;
    SendMessageW(historyList_, LB_RESETCONTENT, 0, 0);
    for (const auto& e : history_.entries()) {
        std::string line = e.first + " = " + e.second;
        SendMessageW(historyList_, LB_ADDSTRING, 0,
                     reinterpret_cast<LPARAM>(toWide(line).c_str()));
    }
}

void CalculatorWindow::onToolbarButton(int index) {
    switch (index) {
        case 0: memory_.clear(); break;
        case 1: if (memory_.hasValue()) insertText(CalculatorEngine::formatNumber(memory_.recall())); break;
        case 2: memory_.add(currentValue()); break;
        case 3: memory_.subtract(currentValue()); break;
        case 4: memory_.set(currentValue()); break;
        case 5: {
            engine_.setAngleMode(engine_.angleMode() == CalculatorEngine::AngleMode::Degrees
                                     ? CalculatorEngine::AngleMode::Radians
                                     : CalculatorEngine::AngleMode::Degrees);
            updatePreview();
            break;
        }
        case 6: setHistoryVisible(!historyVisible_); break;
        case 7: scientific_ = !scientific_; layoutGrid(); break;
        case 8: darkTheme_ = !darkTheme_; applyTheme(); break;
        case 9: if (hasLastResult_) insertText(lastResultText_); break;
    }
}

double CalculatorWindow::currentValue() const {
    Value v = engine_.evaluate(fromWide(getText(edit_)));
    return v.isError ? 0.0 : v.number;
}

}  // namespace calc
