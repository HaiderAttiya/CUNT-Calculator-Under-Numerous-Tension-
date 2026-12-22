#pragma once

#include "CalculatorEngine.h"
#include "History.h"
#include "Memory.h"
#include "Theme.h"

#include <windows.h>

#include <string>
#include <vector>

namespace calc {

// Native Win32 calculator window: owner-drawn rounded buttons,
// live preview, history list, memory controls, DEG/RAD, light/dark theme.
class CalculatorWindow {
public:
    explicit CalculatorWindow(HINSTANCE instance);
    ~CalculatorWindow();

    HWND handle() const { return hwnd_; }

    static LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

private:
    enum class Action {
        None, Clear, Backspace, Evaluate, Negate, Ans,
        MemClear, MemRecall, MemAdd, MemSubtract, MemStore
    };
    enum class Kind { Digit, Function, Operator, Equals };

    struct ButtonDef {
        const wchar_t* label;
        std::string insert;  // text inserted at cursor; empty => action
        Action action = Action::None;
        Kind kind = Kind::Function;
        bool scientificOnly = false;
    };

    HINSTANCE instance_;
    HWND hwnd_ = nullptr;
    HWND edit_ = nullptr;
    HWND preview_ = nullptr;
    HWND historyList_ = nullptr;
    HWND toolbarButtons_[10] = {};

    CalculatorEngine engine_;
    History history_;
    Memory memory_;
    std::string lastResultText_;
    bool hasLastResult_ = false;
    bool scientific_ = false;
    bool darkTheme_ = true;
    bool historyVisible_ = false;
    ColorScheme scheme_;

    HFONT displayFont_ = nullptr;
    HFONT buttonFont_ = nullptr;
    HFONT previewFont_ = nullptr;
    HBRUSH editBrush_ = nullptr;
    HBRUSH toolbarBrush_ = nullptr;

    std::vector<ButtonDef> defs_;
    std::vector<HWND> gridButtons_;
    std::vector<ButtonDef> gridDefs_;  // parallel to gridButtons_

    UINT dpi_ = 96;

    LRESULT handleMessage(UINT msg, WPARAM wParam, LPARAM lParam);
    void createControls();
    void createToolbar();
    void buildDefs();
    void layoutGrid();
    void destroyGridButtons();
    void drawButton(DRAWITEMSTRUCT& dis);
    void insertText(const std::string& text);
    void backspace();
    void negate();
    void clearDisplay();
    void evaluate();
    void updatePreview();
    void applyTheme();
    void setHistoryVisible(bool visible);
    void refreshHistoryList();
    void onToolbarButton(int index);
    double currentValue() const;
    void rebuildFonts();
    static std::wstring toWide(const std::string& s);
    static std::string fromWide(const std::wstring& w);
    static std::wstring getText(HWND control);
};

}  // namespace calc
