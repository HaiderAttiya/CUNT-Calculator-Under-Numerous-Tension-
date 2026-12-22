#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace calc {

// Bounded, newest-first calculation history.
class History {
public:
    static constexpr std::size_t kMaxEntries = 100;

    void add(std::string expression, std::string result) {
        entries_.insert(entries_.begin(), {std::move(expression), std::move(result)});
        if (entries_.size() > kMaxEntries) entries_.pop_back();
    }
    void clear() { entries_.clear(); }
    [[nodiscard]] std::size_t size() const { return entries_.size(); }
    [[nodiscard]] const std::vector<std::pair<std::string, std::string>>& entries() const {
        return entries_;
    }

private:
    std::vector<std::pair<std::string, std::string>> entries_;
};

}  // namespace calc
