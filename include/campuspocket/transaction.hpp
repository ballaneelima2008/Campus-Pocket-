#pragma once

#include <string>
#include <vector>
#include "campuspocket/money.hpp"

namespace campuspocket {

enum class TransactionType {
    Income,
    Expense
};

struct Transaction {
    std::string id;
    std::string description;
    std::string category;
    TransactionType type;
    Money amount;
};

Money calculate_balance(const Money& opening_balance,
                        const std::vector<Transaction>& transactions);

} // namespace campuspocket
