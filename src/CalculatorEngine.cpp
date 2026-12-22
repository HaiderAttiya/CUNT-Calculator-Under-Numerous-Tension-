#include "CalculatorEngine.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <set>

namespace calc {
namespace {

// ----------------------------- helpers -------------------------------------

constexpr double kPi = 3.14159265358979323846;
constexpr double kE = 2.71828182845904523536;
constexpr double kTau = 6.28318530717958647692;
constexpr double kPhi = 1.61803398874989484820;

bool isFinite(double v) { return std::isfinite(v); }

Value checked(double v, ErrorKind overflowKind, const char* what) {
    if (std::isnan(v)) return Value::error(ErrorKind::Domain, std::string(what) + " is undefined");
    if (std::isinf(v)) return Value::error(overflowKind, std::string(what) + " overflow");
    return Value::ok(v);
}

// ----------------------------- Parser --------------------------------------
// Recursive descent:
//   expression -> term (('+'|'-') term)*
//   term       -> unary (('*'|'/') unary)*
//   unary      -> ('-'|'+') unary | power
//   power      -> postfix ('^' unary)?       // right associative
//   postfix    -> primary ('!'|'%'?)*        // % is postfix percent
//   primary    -> number | constant | function '(' expression ')'
//                | '(' expression ')' | '-' primary handled via unary
class Parser {
public:
    Parser(std::string_view input, CalculatorEngine::AngleMode mode) : s_(input), mode_(mode) {}

    Value parse() {
        skipSpace();
        if (pos_ >= s_.size()) return Value::error(ErrorKind::Empty, "Empty expression");
        Value v = parseExpression();
        if (v.isError) return v;
        skipSpace();
        if (pos_ < s_.size()) {
            if (s_[pos_] == ')') return Value::error(ErrorKind::UnbalancedParentheses, "Unbalanced ')'");
            return Value::error(ErrorKind::TrailingInput, std::string("Unexpected '") + s_[pos_] + "'");
        }
        return v;
    }

private:
    std::string_view s_;
    std::size_t pos_ = 0;
    CalculatorEngine::AngleMode mode_;

    void skipSpace() {
        while (pos_ < s_.size() && (s_[pos_] == ' ' || s_[pos_] == '\t')) ++pos_;
    }
    bool consume(char c) {
        skipSpace();
        if (pos_ < s_.size() && s_[pos_] == c) { ++pos_; return true; }
        return false;
    }
    bool peek(char c) {
        skipSpace();
        return pos_ < s_.size() && s_[pos_] == c;
    }

    Value parseExpression() {
        Value lhs = parseTerm();
        if (lhs.isError) return lhs;
        while (true) {
            skipSpace();
            if (consume('+')) {
                Value rhs = parseTerm();
                if (rhs.isError) return rhs;
                lhs = checked(lhs.number + rhs.number, ErrorKind::Overflow, "Addition");
            } else if (consume('-')) {
                Value rhs = parseTerm();
                if (rhs.isError) return rhs;
                lhs = checked(lhs.number - rhs.number, ErrorKind::Overflow, "Subtraction");
            } else break;
        }
        return lhs;
    }

    Value parseTerm() {
        Value lhs = parseUnary();
        if (lhs.isError) return lhs;
        while (true) {
            skipSpace();
            if (consume('*')) {
                Value rhs = parseUnary();
                if (rhs.isError) return rhs;
                lhs = checked(lhs.number * rhs.number, ErrorKind::Overflow, "Multiplication");
            } else if (consume('/')) {
                Value rhs = parseUnary();
                if (rhs.isError) return rhs;
                if (rhs.number == 0.0) return Value::error(ErrorKind::DivisionByZero, "Division by zero");
                lhs = checked(lhs.number / rhs.number, ErrorKind::Overflow, "Division");
            } else break;
        }
        return lhs;
    }

    Value parseUnary() {
        skipSpace();
        if (consume('-')) {
            Value v = parseUnary();
            if (v.isError) return v;
            return checked(-v.number, ErrorKind::Overflow, "Negation");
        }
        if (consume('+')) return parseUnary();
        return parsePower();
    }

    Value parsePower() {
        Value base = parsePostfix();
        if (base.isError) return base;
        skipSpace();
        if (peek('^')) {
            ++pos_;
            Value exp = parseUnary();  // right-associative, allows 2^-3
            if (exp.isError) return exp;
            double r = std::pow(base.number, exp.number);
            if (std::isnan(r)) return Value::error(ErrorKind::Domain, "Power result is undefined");
            if (std::isinf(r)) return Value::error(ErrorKind::Overflow, "Power overflow");
            return Value::ok(r);
        }
        return base;
    }

    Value parsePostfix() {
        Value v = parsePrimary();
        if (v.isError) return v;
        while (true) {
            skipSpace();
            if (peek('!')) {
                ++pos_;
                v = applyFactorial(v.number);
                if (v.isError) return v;
            } else if (peek('%')) {
                ++pos_;
                v = checked(v.number / 100.0, ErrorKind::Overflow, "Percent");
                if (v.isError) return v;
            } else break;
        }
        return v;
    }

    static Value applyFactorial(double x) {
        if (x < 0.0) return Value::error(ErrorKind::Factorial, "Factorial of negative number");
        if (std::floor(x) != x) return Value::error(ErrorKind::Factorial, "Factorial of non-integer");
        if (x > 170.0) return Value::error(ErrorKind::Overflow, "Factorial overflow");
        double r = 1.0;
        for (std::uint64_t i = 2; i <= static_cast<std::uint64_t>(x); ++i) r *= static_cast<double>(i);
        return checked(r, ErrorKind::Overflow, "Factorial");
    }

    Value parsePrimary() {
        skipSpace();
        if (pos_ >= s_.size()) return Value::error(ErrorKind::Syntax, "Unexpected end of expression");

        if (peek('(')) {
            ++pos_;
            Value v = parseExpression();
            if (v.isError) return v;
            skipSpace();
            if (!consume(')')) return Value::error(ErrorKind::UnbalancedParentheses, "Missing ')'");
            return v;
        }

        if (std::isdigit(static_cast<unsigned char>(s_[pos_])) || s_[pos_] == '.') return parseNumber();

        if (std::isalpha(static_cast<unsigned char>(s_[pos_]))) return parseName();

        return Value::error(ErrorKind::Syntax, std::string("Unexpected '") + s_[pos_] + "'");
    }

    Value parseNumber() {
        const std::size_t start = pos_;
        bool anyDigit = false;
        while (pos_ < s_.size() && std::isdigit(static_cast<unsigned char>(s_[pos_]))) { ++pos_; anyDigit = true; }
        if (pos_ < s_.size() && s_[pos_] == '.') {
            ++pos_;
            while (pos_ < s_.size() && std::isdigit(static_cast<unsigned char>(s_[pos_]))) { ++pos_; anyDigit = true; }
        }
        if (!anyDigit) return Value::error(ErrorKind::Syntax, "Invalid number");
        if (pos_ < s_.size() && (s_[pos_] == 'e' || s_[pos_] == 'E')) {
            std::size_t save = pos_;
            ++pos_;
            if (pos_ < s_.size() && (s_[pos_] == '+' || s_[pos_] == '-')) ++pos_;
            if (pos_ < s_.size() && std::isdigit(static_cast<unsigned char>(s_[pos_]))) {
                while (pos_ < s_.size() && std::isdigit(static_cast<unsigned char>(s_[pos_]))) ++pos_;
            } else {
                pos_ = save;  // not an exponent; leave 'e' for constant handling / trailing check
            }
        }
        double v = 0.0;
        const auto res = std::from_chars(s_.data() + start, s_.data() + pos_, v);
        if (res.ec == std::errc::result_out_of_range)
            return Value::error(ErrorKind::Overflow, "Number too large");
        if (res.ec != std::errc() || res.ptr != s_.data() + pos_)
            return Value::error(ErrorKind::Syntax, "Invalid number");
        return checked(v, ErrorKind::Overflow, "Number");
    }

    Value parseName() {
        const std::size_t start = pos_;
        while (pos_ < s_.size() && std::isalpha(static_cast<unsigned char>(s_[pos_]))) ++pos_;
        std::string name(s_.data() + start, pos_ - start);

        static const std::map<std::string, double> constants = {
            {"pi", kPi}, {"e", kE}, {"tau", kTau}, {"phi", kPhi},
        };
        if (auto it = constants.find(name); it != constants.end()) return Value::ok(it->second);

        skipSpace();
        if (!peek('(')) return Value::error(ErrorKind::UnknownFunction, "Unknown name '" + name + "'");
        ++pos_;
        Value arg = parseExpression();
        if (arg.isError) return arg;
        skipSpace();
        if (!consume(')')) return Value::error(ErrorKind::UnbalancedParentheses, "Missing ')' after function");
        return applyFunction(name, arg.number);
    }

    double toRad(double v) const {
        return mode_ == CalculatorEngine::AngleMode::Degrees ? v * kPi / 180.0 : v;
    }
    double fromRad(double v) const {
        return mode_ == CalculatorEngine::AngleMode::Degrees ? v * 180.0 / kPi : v;
    }

    Value applyFunction(const std::string& name, double x) {
        auto domain = [&](const char* m) { return Value::error(ErrorKind::Domain, m); };
        if (name == "sin") return checked(std::sin(toRad(x)), ErrorKind::Overflow, "sin");
        if (name == "cos") return checked(std::cos(toRad(x)), ErrorKind::Overflow, "cos");
        if (name == "tan") {
            double r = toRad(x);
            if (std::fabs(std::cos(r)) < 1e-15) return domain("tan is undefined at this angle");
            return checked(std::tan(r), ErrorKind::Overflow, "tan");
        }
        if (name == "asin") {
            if (x < -1.0 || x > 1.0) return domain("asin requires -1 <= x <= 1");
            return checked(fromRad(std::asin(x)), ErrorKind::Overflow, "asin");
        }
        if (name == "acos") {
            if (x < -1.0 || x > 1.0) return domain("acos requires -1 <= x <= 1");
            return checked(fromRad(std::acos(x)), ErrorKind::Overflow, "acos");
        }
        if (name == "atan") return checked(fromRad(std::atan(x)), ErrorKind::Overflow, "atan");
        if (name == "sinh") return checked(std::sinh(x), ErrorKind::Overflow, "sinh");
        if (name == "cosh") return checked(std::cosh(x), ErrorKind::Overflow, "cosh");
        if (name == "tanh") return checked(std::tanh(x), ErrorKind::Overflow, "tanh");
        if (name == "asinh") return checked(std::asinh(x), ErrorKind::Overflow, "asinh");
        if (name == "acosh") {
            if (x < 1.0) return domain("acosh requires x >= 1");
            return checked(std::acosh(x), ErrorKind::Overflow, "acosh");
        }
        if (name == "atanh") {
            if (x <= -1.0 || x >= 1.0) return domain("atanh requires -1 < x < 1");
            return checked(std::atanh(x), ErrorKind::Overflow, "atanh");
        }
        if (name == "ln") {
            if (x <= 0.0) return domain("ln requires x > 0");
            return checked(std::log(x), ErrorKind::Overflow, "ln");
        }
        if (name == "log") {
            if (x <= 0.0) return domain("log requires x > 0");
            return checked(std::log10(x), ErrorKind::Overflow, "log");
        }
        if (name == "exp") return checked(std::exp(x), ErrorKind::Overflow, "exp");
        if (name == "sqrt") {
            if (x < 0.0) return domain("sqrt requires x >= 0");
            return checked(std::sqrt(x), ErrorKind::Overflow, "sqrt");
        }
        if (name == "cbrt") return checked(std::cbrt(x), ErrorKind::Overflow, "cbrt");
        if (name == "abs") return checked(std::fabs(x), ErrorKind::Overflow, "abs");
        if (name == "floor") return Value::ok(std::floor(x));
        if (name == "ceil") return Value::ok(std::ceil(x));
        if (name == "round") return Value::ok(std::round(x));
        return Value::error(ErrorKind::UnknownFunction, "Unknown function '" + name + "'");
    }
};

}  // namespace

Value CalculatorEngine::evaluate(std::string_view expression) const {
    Parser parser(expression, angleMode_);
    Value v = parser.parse();
    if (v.isError) return v;
    if (!isFinite(v.number)) return Value::error(ErrorKind::Overflow, "Result overflow");
    return v;
}

std::string CalculatorEngine::format(const Value& v) {
    if (v.isError) return v.message;
    return formatNumber(v.number);
}

std::string CalculatorEngine::formatNumber(double v) {
    if (std::isnan(v)) return "NaN";
    if (std::isinf(v)) return v > 0 ? "Infinity" : "-Infinity";
    if (v == 0.0) return "0";
    // Shortest round-trip representation, then switch to scientific when
    // the magnitude is very large or very small.
    char buf[64];
    const auto res = std::to_chars(buf, buf + sizeof(buf), v);
    if (res.ec != std::errc()) return "0";
    std::string s(buf, res.ptr);
    if (std::fabs(v) >= 1e15 || (std::fabs(v) < 1e-9 && std::fabs(v) > 0.0)) {
        const auto sci = std::to_chars(buf, buf + sizeof(buf), v, std::chars_format::scientific, 8);
        if (sci.ec == std::errc()) s = std::string(buf, sci.ptr);
    }
    return s;
}

}  // namespace calc
