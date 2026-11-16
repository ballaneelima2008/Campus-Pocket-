#include "campuspocket/transaction.hpp"

#include <stdexcept>
#include <vector>

namespace campuspocket {

Money calculate_balance(const Money& opening_balance,
                        const std::vector<Transaction>& transactions) {
    Money balance = opening_balance;

    for (const auto& transaction : transactions) {
        if (transaction.amount < Money::from_paise(0)) {
            throw std::invalid_argument("Transaction amount cannot be negative.");
        }

        if (transaction.type == TransactionType::Income) {
            balance = balance + transaction.amount;
        } else {
            balance = balance - transaction.amount;
        }
    }

    return balance;
}

} // namespace campuspocket
