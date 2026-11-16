#include "campuspocket/money.hpp"

#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace campuspocket {

Money::Money(std::int64_t paise) : paise_(paise) {}

Money Money::from_paise(std::int64_t paise) {
    return Money(paise);
}

Money Money::from_rupees(std::int64_t rupees) {
    if (rupees > std::numeric_limits<std::int64_t>::max() / 100 ||
        rupees < std::numeric_limits<std::int64_t>::min() / 100) {
        throw std::overflow_error("Rupee amount is too large.");
    }
    return Money(rupees * 100);
}

Money Money::parse(const std::string& text) {
    if (text.empty()) {
        throw std::invalid_argument("Amount cannot be empty.");
    }

    std::size_t start = 0;
    bool negative = false;
    if (text[0] == '-') {
        negative = true;
        start = 1;
    } else if (text[0] == '+') {
        start = 1;
    }
    if (start == text.size()) {
        throw std::invalid_argument("Invalid money amount.");
    }

    const std::size_t dot = text.find('.', start);
    const std::string rupees_text = text.substr(
        start, dot == std::string::npos ? std::string::npos : dot - start);
    std::string paise_text = dot == std::string::npos ? "" : text.substr(dot + 1);

    if (dot != std::string::npos && text.find('.', dot + 1) != std::string::npos) {
        throw std::invalid_argument("Invalid money amount.");
    }
    if (rupees_text.empty() && paise_text.empty()) {
        throw std::invalid_argument("Invalid money amount.");
    }
    if (paise_text.size() > 2) {
        throw std::invalid_argument("Use at most two decimal places.");
    }
    if (paise_text.empty()) {
        paise_text = "00";
    } else if (paise_text.size() == 1) {
        paise_text += '0';
    }

    auto digits_only = [](const std::string& value) {
        for (char ch : value) {
            if (ch < '0' || ch > '9') return false;
        }
        return true;
    };

    if ((!rupees_text.empty() && !digits_only(rupees_text)) ||
        (!paise_text.empty() && !digits_only(paise_text))) {
        throw std::invalid_argument("Amount must contain digits and an optional decimal point.");
    }

    std::int64_t rupees = 0;
    std::int64_t paise = 0;
    try {
        rupees = rupees_text.empty() ? 0 : std::stoll(rupees_text);
        paise = std::stoll(paise_text);
    } catch (const std::exception&) {
        throw std::invalid_argument("Money amount is out of range.");
    }

    if (rupees > (std::numeric_limits<std::int64_t>::max() - paise) / 100) {
        throw std::overflow_error("Money amount is too large.");
    }

    std::int64_t total = rupees * 100 + paise;
    if (negative) total = -total;
    return Money(total);
}

std::int64_t Money::paise() const {
    return paise_;
}

std::string Money::to_string() const {
    const bool negative = paise_ < 0;
    // Avoid negating INT64_MIN directly.
    std::uint64_t magnitude = negative
        ? static_cast<std::uint64_t>(-(paise_ + 1)) + 1
        : static_cast<std::uint64_t>(paise_);

    const std::uint64_t rupees = magnitude / 100;
    const std::uint64_t paise = magnitude % 100;

    std::ostringstream out;
    if (negative) out << '-';
    out << "Rs. " << rupees << '.' << std::setw(2) << std::setfill('0') << paise;
    return out.str();
}

Money Money::operator+(const Money& other) const {
    if ((other.paise_ > 0 && paise_ > std::numeric_limits<std::int64_t>::max() - other.paise_) ||
        (other.paise_ < 0 && paise_ < std::numeric_limits<std::int64_t>::min() - other.paise_)) {
        throw std::overflow_error("Money addition overflow.");
    }
    return Money(paise_ + other.paise_);
}

Money Money::operator-(const Money& other) const {
    if ((other.paise_ < 0 && paise_ > std::numeric_limits<std::int64_t>::max() + other.paise_) ||
        (other.paise_ > 0 && paise_ < std::numeric_limits<std::int64_t>::min() + other.paise_)) {
        throw std::overflow_error("Money subtraction overflow.");
    }
    return Money(paise_ - other.paise_);
}

bool Money::operator==(const Money& other) const { return paise_ == other.paise_; }
bool Money::operator!=(const Money& other) const { return !(*this == other); }
bool Money::operator<(const Money& other) const { return paise_ < other.paise_; }
bool Money::operator<=(const Money& other) const { return paise_ <= other.paise_; }
bool Money::operator>(const Money& other) const { return paise_ > other.paise_; }
bool Money::operator>=(const Money& other) const { return paise_ >= other.paise_; }

} // namespace campuspocket
