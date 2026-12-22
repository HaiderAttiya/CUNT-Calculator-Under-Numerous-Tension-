#pragma once

namespace calc {

// Memory register for MC / MR / M+ / M- / MS.
class Memory {
public:
    void set(double v) { value_ = v; has_ = true; }
    void add(double v) { if (!has_) { value_ = 0.0; has_ = true; } value_ += v; }
    void subtract(double v) { if (!has_) { value_ = 0.0; has_ = true; } value_ -= v; }
    void clear() { value_ = 0.0; has_ = false; }
    [[nodiscard]] double recall() const { return value_; }
    [[nodiscard]] bool hasValue() const { return has_; }

private:
    double value_ = 0.0;
    bool has_ = false;
};

}  // namespace calc
