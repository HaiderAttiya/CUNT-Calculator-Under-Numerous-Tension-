#include "CalculatorEngine.h"
#include "History.h"
#include "Memory.h"

#include <cmath>
#include <iostream>
#include <string>

using calc::CalculatorEngine;
using calc::Value;

namespace {

int gPassed = 0;
int gFailed = 0;

bool near(double a, double b, double eps = 1e-9) {
    return std::fabs(a - b) <= eps * std::max(1.0, std::max(std::fabs(a), std::fabs(b)));
}

void expect(bool ok, const std::string& name) {
    if (ok) {
        ++gPassed;
        std::cout << "  PASS  " << name << '\n';
    } else {
        ++gFailed;
        std::cout << "  FAIL  " << name << '\n';
    }
}

void expectValue(CalculatorEngine& eng, const std::string& expr, double expected, const std::string& name) {
    Value v = eng.evaluate(expr);
    bool ok = !v.isError && near(v.number, expected);
    if (!ok) {
        std::cout << "         expr='" << expr << "' expected=" << expected
                  << " got=" << (v.isError ? v.message : std::to_string(v.number)) << '\n';
    }
    expect(ok, name);
}

void expectError(CalculatorEngine& eng, const std::string& expr, calc::ErrorKind kind, const std::string& name) {
    Value v = eng.evaluate(expr);
    expect(v.isError && v.kind == kind, name);
}

void runEngineTests() {
    CalculatorEngine deg;  // default Degrees
    CalculatorEngine rad;
    rad.setAngleMode(CalculatorEngine::AngleMode::Radians);

    // Arithmetic & precedence
    expectValue(deg, "1+2", 3, "addition");
    expectValue(deg, "5-3", 2, "subtraction");
    expectValue(deg, "4*3", 12, "multiplication");
    expectValue(deg, "8/2", 4, "division");
    expectValue(deg, "2+3*4", 14, "multiplication before addition");
    expectValue(deg, "(2+3)*4", 20, "parentheses override precedence");
    expectValue(deg, "10-2-3", 5, "subtraction left-associative");
    expectValue(deg, "16/4/2", 2, "division left-associative");
    expectValue(deg, "2+3*4^2", 50, "power before multiplication");
    expectValue(deg, "((1+2)*(3+4))", 21, "nested parentheses");
    expectValue(deg, "2*-3", -6, "unary minus after operator");
    expectValue(deg, "--5", 5, "double unary minus");
    expectValue(deg, "-3+5", 2, "leading unary minus");
    expectValue(deg, "  7  +  8  ", 15, "whitespace tolerated");

    // Powers
    expectValue(deg, "2^10", 1024, "integer power");
    expectValue(deg, "2^3^2", 512, "power right-associative");
    expectValue(deg, "2^-2", 0.25, "negative exponent");
    expectValue(deg, "9^0.5", 3, "fractional power");
    expectValue(deg, "(-2)^3", -8, "negative base odd power");
    expectValue(deg, "5^0", 1, "zero exponent");

    // Roots
    expectValue(deg, "sqrt(16)", 4, "sqrt integer");
    expectValue(deg, "sqrt(2)", 1.4142135623730951, "sqrt irrational");
    expectValue(deg, "cbrt(27)", 3, "cube root");
    expectValue(deg, "cbrt(-8)", -2, "cube root negative");

    // Trigonometry degrees
    expectValue(deg, "sin(30)", 0.5, "sin degrees");
    expectValue(deg, "cos(60)", 0.5, "cos degrees");
    expectValue(deg, "tan(45)", 1.0, "tan degrees");
    expectValue(deg, "sin(90)", 1.0, "sin 90 deg");
    expectValue(deg, "cos(180)", -1.0, "cos 180 deg");
    expectValue(deg, "asin(1)", 90, "asin degrees");
    expectValue(deg, "acos(0)", 90, "acos degrees");
    expectValue(deg, "atan(1)", 45, "atan degrees");

    // Trigonometry radians
    expectValue(rad, "sin(pi/2)", 1.0, "sin radians");
    expectValue(rad, "cos(pi)", -1.0, "cos radians");
    expectValue(rad, "tan(pi/4)", 1.0, "tan radians");
    expectValue(rad, "asin(1)", 1.5707963267948966, "asin radians");

    // Hyperbolic
    expectValue(deg, "sinh(0)", 0.0, "sinh zero");
    expectValue(deg, "cosh(0)", 1.0, "cosh zero");
    expectValue(deg, "tanh(0)", 0.0, "tanh zero");
    expectValue(deg, "asinh(0)", 0.0, "asinh zero");
    expectValue(deg, "acosh(1)", 0.0, "acosh one");
    expectValue(deg, "atanh(0)", 0.0, "atanh zero");

    // Logarithms / exponentials
    expectValue(deg, "ln(e)", 1.0, "ln e");
    expectValue(deg, "ln(1)", 0.0, "ln one");
    expectValue(deg, "log(100)", 2.0, "log10");
    expectValue(deg, "log(1000)", 3.0, "log10 thousand");
    expectValue(deg, "exp(0)", 1.0, "exp zero");
    expectValue(deg, "exp(1)", 2.718281828459045, "exp one");

    // Factorial
    expectValue(deg, "5!", 120, "factorial 5");
    expectValue(deg, "0!", 1, "factorial 0");
    expectValue(deg, "10!", 3628800, "factorial 10");
    expectValue(deg, "(3+2)!", 120, "factorial of parenthesized");
    expectValue(deg, "3!*2", 12, "factorial binds tighter than multiply");

    // Percent
    expectValue(deg, "50%", 0.5, "percent");
    expectValue(deg, "200*10%", 20, "percent in expression");

    // Constants
    expectValue(deg, "pi", 3.141592653589793, "pi constant");
    expectValue(deg, "e", 2.718281828459045, "e constant");
    expectValue(deg, "tau", 6.283185307179586, "tau constant");
    expectValue(deg, "phi", 1.618033988749895, "phi constant");
    expectValue(deg, "2*pi", 6.283185307179586, "pi in expression");

    // Misc functions
    expectValue(deg, "abs(-7)", 7, "abs negative");
    expectValue(deg, "abs(7)", 7, "abs positive");
    expectValue(deg, "floor(3.7)", 3, "floor");
    expectValue(deg, "ceil(3.2)", 4, "ceil");
    expectValue(deg, "round(3.5)", 4, "round");

    // Numbers
    expectValue(deg, "1.5+1.5", 3, "decimal addition");
    expectValue(deg, ".5*2", 1, "leading decimal point");
    expectValue(deg, "1e3", 1000, "scientific notation");
    expectValue(deg, "2.5e-1", 0.25, "scientific negative exponent");

    // Errors
    expectError(deg, "", calc::ErrorKind::Empty, "empty expression");
    expectError(deg, "1/0", calc::ErrorKind::DivisionByZero, "division by zero");
    expectError(deg, "sqrt(-1)", calc::ErrorKind::Domain, "sqrt negative");
    expectError(deg, "ln(0)", calc::ErrorKind::Domain, "ln zero");
    expectError(deg, "ln(-5)", calc::ErrorKind::Domain, "ln negative");
    expectError(deg, "log(0)", calc::ErrorKind::Domain, "log zero");
    expectError(deg, "asin(2)", calc::ErrorKind::Domain, "asin out of range");
    expectError(deg, "acos(-2)", calc::ErrorKind::Domain, "acos out of range");
    expectError(deg, "(-1)!", calc::ErrorKind::Factorial, "factorial negative");
    expectError(deg, "2.5!", calc::ErrorKind::Factorial, "factorial non-integer");
    expectError(deg, "171!", calc::ErrorKind::Overflow, "factorial overflow");
    expectError(deg, "tan(90)", calc::ErrorKind::Domain, "tan 90 deg undefined");
    expectError(deg, "10^400", calc::ErrorKind::Overflow, "power overflow");
    expectError(deg, "exp(1000)", calc::ErrorKind::Overflow, "exp overflow");
    expectError(deg, "(1+2", calc::ErrorKind::UnbalancedParentheses, "missing close paren");
    expectError(deg, "1+2)", calc::ErrorKind::UnbalancedParentheses, "extra close paren");
    expectError(deg, "foo(1)", calc::ErrorKind::UnknownFunction, "unknown function");
    expectError(deg, "1+*", calc::ErrorKind::Syntax, "syntax error trailing operator");
    expectError(deg, "1 2", calc::ErrorKind::TrailingInput, "trailing input");
    expectError(deg, "acosh(0.5)", calc::ErrorKind::Domain, "acosh below 1");
    expectError(deg, "atanh(1)", calc::ErrorKind::Domain, "atanh at boundary");

    // Formatting
    expect(CalculatorEngine::formatNumber(42.0) == "42", "format integer");
    expect(CalculatorEngine::formatNumber(0.5) == "0.5", "format fraction");
    expect(CalculatorEngine::formatNumber(1e15) == "1.00000000e+15" ||
           CalculatorEngine::formatNumber(1e15).find('e') != std::string::npos,
           "format large number uses scientific");
}

void runHistoryTests() {
    calc::History h;
    expect(h.size() == 0, "history starts empty");
    h.add("1+1", "2");
    h.add("2+2", "4");
    expect(h.size() == 2, "history adds entries");
    expect(h.entries().front().first == "2+2", "history newest first");
    expect(h.entries().front().second == "4", "history stores result");
    h.clear();
    expect(h.size() == 0, "history clears");
    for (int i = 0; i < 150; ++i) h.add("x", "y");
    expect(h.size() == calc::History::kMaxEntries, "history bounded at 100");
}

void runMemoryTests() {
    calc::Memory m;
    expect(!m.hasValue(), "memory starts empty");
    m.set(5.0);
    expect(m.hasValue() && m.recall() == 5.0, "memory set/recall");
    m.add(2.0);
    expect(m.recall() == 7.0, "memory M+");
    m.subtract(1.0);
    expect(m.recall() == 6.0, "memory M-");
    m.clear();
    expect(!m.hasValue() && m.recall() == 0.0, "memory clear");
}

}  // namespace

int main() {
    std::cout << "CalculatorEngine tests\n";
    runEngineTests();
    std::cout << "History tests\n";
    runHistoryTests();
    std::cout << "Memory tests\n";
    runMemoryTests();
    std::cout << "\nPassed: " << gPassed << "  Failed: " << gFailed << '\n';
    return gFailed == 0 ? 0 : 1;
}
