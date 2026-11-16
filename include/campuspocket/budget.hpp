#pragma once

#include <cstdint>
#include "campuspocket/money.hpp"

namespace campuspocket {

struct BudgetPlan {
    Money available_funds;
    Money reserved_expenses;
    Money protected_savings;
    std::int64_t days_remaining;
};

struct BudgetResult {
    Money uncommitted_money;
    Money daily_safe_to_spend;
    bool has_shortfall;
};

BudgetResult calculate_budget(const BudgetPlan& plan);

} // namespace campuspocket
