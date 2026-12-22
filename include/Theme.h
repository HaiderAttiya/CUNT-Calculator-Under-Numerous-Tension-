#pragma once

#include <windows.h>

namespace calc {

struct ColorScheme {
    COLORREF windowBg{};
    COLORREF displayBg{};
    COLORREF text{};
    COLORREF secondaryText{};
    COLORREF accent{};
    COLORREF buttonDigit{};
    COLORREF buttonDigitText{};
    COLORREF buttonFunction{};
    COLORREF buttonFunctionText{};
    COLORREF buttonOperator{};
    COLORREF buttonOperatorText{};
    COLORREF buttonEquals{};
    COLORREF buttonEqualsText{};
    COLORREF border{};
};

struct Theme {
    static ColorScheme dark() {
        ColorScheme c;
        c.windowBg = RGB(32, 32, 32);
        c.displayBg = RGB(26, 26, 26);
        c.text = RGB(240, 240, 240);
        c.secondaryText = RGB(160, 160, 160);
        c.accent = RGB(0, 120, 215);
        c.buttonDigit = RGB(58, 58, 58);
        c.buttonDigitText = RGB(240, 240, 240);
        c.buttonFunction = RGB(68, 68, 68);
        c.buttonFunctionText = RGB(240, 240, 240);
        c.buttonOperator = RGB(0, 120, 215);
        c.buttonOperatorText = RGB(255, 255, 255);
        c.buttonEquals = RGB(0, 120, 215);
        c.buttonEqualsText = RGB(255, 255, 255);
        c.border = RGB(80, 80, 80);
        return c;
    }
    static ColorScheme light() {
        ColorScheme c;
        c.windowBg = RGB(240, 240, 240);
        c.displayBg = RGB(255, 255, 255);
        c.text = RGB(20, 20, 20);
        c.secondaryText = RGB(110, 110, 110);
        c.accent = RGB(0, 120, 215);
        c.buttonDigit = RGB(255, 255, 255);
        c.buttonDigitText = RGB(20, 20, 20);
        c.buttonFunction = RGB(230, 230, 230);
        c.buttonFunctionText = RGB(20, 20, 20);
        c.buttonOperator = RGB(0, 120, 215);
        c.buttonOperatorText = RGB(255, 255, 255);
        c.buttonEquals = RGB(0, 120, 215);
        c.buttonEqualsText = RGB(255, 255, 255);
        c.border = RGB(200, 200, 200);
        return c;
    }
};

}  // namespace calc
