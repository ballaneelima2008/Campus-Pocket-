#pragma once

#include "campuspocket/money.hpp"

#include <string>

namespace campuspocket {

struct CategoryBudget {
    std::string category;
    int month;
    int year;
    Money amount;
};

struct CategoryBudgetSummary {
    CategoryBudget budget;
    Money spent;
    Money remaining;
    int percentage_used;
    bool over_budget;
};

}
