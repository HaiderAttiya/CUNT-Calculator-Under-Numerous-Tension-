#pragma once

#include <string>
#include <string_view>

namespace calc {

// Result of an evaluation. Either holds a finite number or an error.
enum class ErrorKind {
    None,
    Empty,
    Syntax,
    DivisionByZero,
    Domain,
    Overflow,
    Factorial,
    UnknownFunction,
    UnbalancedParentheses,
    TrailingInput
};

struct Value {
    double number = 0.0;
    bool isError = false;
    ErrorKind kind = ErrorKind::None;
    std::string message;

    static Value ok(double v) {
        Value r;
        r.number = v;
        r.isError = false;
        r.kind = ErrorKind::None;
        return r;
    }
    static Value error(ErrorKind k, std::string m) {
        Value r;
        r.number = 0.0;
        r.isError = true;
        r.kind = k;
        r.message = std::move(m);
        return r;
    }
};

// Pure calculation engine: parsing, precedence, functions, constants,
// domain validation. No GUI dependencies.
class CalculatorEngine {
public:
    enum class AngleMode { Degrees, Radians };

    void setAngleMode(AngleMode mode) { angleMode_ = mode; }
    [[nodiscard]] AngleMode angleMode() const { return angleMode_; }

    // Evaluate an expression such as "2 + 3 * (4 - 1)" or "sin(pi / 2)".
    // Supported: + - * / ^ ( ) ! %, functions sin/cos/tan/asin/acos/atan,
    // sinh/cosh/tanh/asinh/acosh/atanh, ln/log/exp/sqrt/cbrt/abs/floor/
    // ceil/round, constants pi/e/tau/phi, unary +/-.
    [[nodiscard]] Value evaluate(std::string_view expression) const;

    // Format a Value for display. Errors yield their message text.
    static std::string format(const Value& v);
    static std::string formatNumber(double v);

private:
    AngleMode angleMode_ = AngleMode::Degrees;
};

}  // namespace calc
