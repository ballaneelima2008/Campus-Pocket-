#include "campuspocket/budget.hpp"

#include <stdexcept>

namespace campuspocket {

BudgetResult calculate_budget(const BudgetPlan& plan) {
    const Money zero = Money::from_paise(0);

    if (plan.available_funds < zero ||
        plan.reserved_expenses < zero ||
        plan.protected_savings < zero) {
        throw std::invalid_argument("Budget amounts cannot be negative.");
    }
    if (plan.days_remaining <= 0) {
        throw std::invalid_argument("Days remaining must be greater than zero.");
    }

    const Money uncommitted =
        plan.available_funds - plan.reserved_expenses - plan.protected_savings;

    if (uncommitted < zero) {
        return {uncommitted, zero, true};
    }

    const std::int64_t daily_paise =
        uncommitted.paise() / plan.days_remaining;

    return {uncommitted, Money::from_paise(daily_paise), false};
}

} // namespace campuspocket
