#pragma once

#include <cstdint>
#include <string>

namespace campuspocket {

class Money {
public:
    Money() = default;

    static Money from_paise(std::int64_t paise);
    static Money from_rupees(std::int64_t rupees);
    static Money parse(const std::string& text);

    std::int64_t paise() const;
    std::string to_string() const;

    Money operator+(const Money& other) const;
    Money operator-(const Money& other) const;
    bool operator==(const Money& other) const;
    bool operator!=(const Money& other) const;
    bool operator<(const Money& other) const;
    bool operator<=(const Money& other) const;
    bool operator>(const Money& other) const;
    bool operator>=(const Money& other) const;

private:
    explicit Money(std::int64_t paise);
    std::int64_t paise_ = 0;
};

} // namespace campuspocket
