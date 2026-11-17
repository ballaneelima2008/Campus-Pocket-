#include "campuspocket/budget.hpp"
#include "campuspocket/database.hpp"
#include "campuspocket/money.hpp"
#include "campuspocket/transaction.hpp"

#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using campuspocket::BudgetPlan;
using campuspocket::Money;
using campuspocket::Transaction;
using campuspocket::TransactionType;

namespace {

int failures = 0;

void check(bool condition, const std::string& name) {
    if (condition) {
        std::cout << "[PASS] " << name << '\n';
    } else {
        std::cerr << "[FAIL] " << name << '\n';
        ++failures;
    }
}

template <typename Function>
void check_throws(Function function, const std::string& name) {
    try {
        function();
        check(false, name);
    } catch (const std::exception&) {
        check(true, name);
    }
}

void test_money() {
    check(Money::parse("125.50").paise() == 12550, "parse rupees and paise");
    check(Money::parse("12.5").to_string() == "Rs. 12.50", "format one decimal place");
    check(Money::parse("0.09").paise() == 9, "preserve small paise values");
    check((Money::parse("10.00") + Money::parse("2.25")).to_string() == "Rs. 12.25",
          "money addition");
    check((Money::parse("10.00") - Money::parse("2.25")).to_string() == "Rs. 7.75",
          "money subtraction");
    check_throws([] { (void)Money::parse("1.234"); }, "reject more than two decimal places");
    check_throws([] { (void)Money::parse("hello"); }, "reject invalid amount");
}

void test_balance() {
    std::vector<Transaction> transactions{
        {"1", "Allowance", "Income", TransactionType::Income, Money::parse("6000")},
        {"2", "Bus", "Travel", TransactionType::Expense, Money::parse("300.50")},
        {"3", "Refund", "Refund", TransactionType::Income, Money::parse("50")}
    };
    check(campuspocket::calculate_balance(Money::parse("0"), transactions).to_string()
              == "Rs. 5749.50",
          "calculate balance from transaction ledger");

    transactions.push_back(
        {"4", "Invalid", "Test", TransactionType::Expense, Money::parse("-1")});
    check_throws(
        [&] { (void)campuspocket::calculate_balance(Money::parse("0"), transactions); },
        "reject negative transaction amounts");
}

void test_budget() {
    auto result = campuspocket::calculate_budget(
        BudgetPlan{Money::parse("2000"), Money::parse("500"), Money::parse("300"), 20});
    check(result.uncommitted_money == Money::parse("1200"), "calculate uncommitted money");
    check(result.daily_safe_to_spend == Money::parse("60"), "calculate daily safe-to-spend");

    auto shortfall = campuspocket::calculate_budget(
        BudgetPlan{Money::parse("500"), Money::parse("400"), Money::parse("200"), 10});
    check(shortfall.has_shortfall, "detect reservation shortfall");
    check(shortfall.uncommitted_money == Money::parse("-100"), "report shortfall amount");
    check(shortfall.daily_safe_to_spend == Money::parse("0"), "do not suggest negative daily spending");

    check_throws(
        [] {
            (void)campuspocket::calculate_budget(
                BudgetPlan{Money::parse("100"), Money::parse("0"), Money::parse("0"), 0});
        },
        "reject zero days remaining");
}


void test_database() {
    const std::string path = "campuspocket_test.db";
    std::remove(path.c_str());
    {
        campuspocket::Database db(path);
        Transaction first{"", "Allowance", "Income", TransactionType::Income, Money::parse("5000")};
        const std::string id1 = db.save_transaction(first);
        Transaction second{"", "Lunch", "Food", TransactionType::Expense, Money::parse("120.50")};
        const std::string id2 = db.save_transaction(second);
        check(id1 == "TX-1", "database generates stable first transaction ID");
        check(id2 == "TX-2", "database generates stable second transaction ID");
        auto all = db.list_transactions();
        check(all.size() == 2, "database lists saved transactions");
        check(all[0].amount == Money::parse("5000"), "database preserves exact money amount");
        check_throws([&] {
            Transaction invalid{"", "", "Food", TransactionType::Expense, Money::parse("10")};
            (void)db.save_transaction(invalid);
        }, "database rejects empty descriptions");

        db.save_category_budget({
            "Food", 11, 2026, Money::parse("100")
        });

        Transaction cashback{
            "", "Cashback", "Food", TransactionType::Income, Money::parse("50")
        };
        db.save_transaction(cashback);

        auto summaries = db.list_category_budget_summaries(11, 2026);

        check(summaries.size() == 1, "database lists monthly category budgets");

        if (!summaries.empty()) {
            check(summaries[0].spent == Money::parse("120.50"),
                  "budget counts expenses and ignores income");
            check(summaries[0].remaining == Money::parse("-20.50"),
                  "budget calculates remaining amount");
            check(summaries[0].percentage_used == 120,
                  "budget calculates percentage used");
            check(summaries[0].over_budget,
                  "budget detects overspending");
        }

        db.save_category_budget({
            "Food", 11, 2026, Money::parse("200")
        });

        summaries = db.list_category_budget_summaries(11, 2026);

        if (!summaries.empty()) {
            check(summaries[0].remaining == Money::parse("79.50"),
                  "saving existing budget updates its amount");
            check(!summaries[0].over_budget,
                  "updated budget clears overspending");
        }
    }
    {
        campuspocket::Database db(path);
        const auto all = db.list_transactions();
        check(all.size() == 3, "transactions persist after reopening database");
        check(all[0].id == "TX-1" && all[1].id == "TX-2", "transaction IDs remain stable after reopening");
        check(db.delete_transaction("TX-1"), "delete existing transaction");
        check(!db.delete_transaction("TX-999"), "deleting missing transaction reports false");
        Transaction next{"", "Bus", "Travel", TransactionType::Expense, Money::parse("30")};
        check(db.save_transaction(next) == "TX-4", "database IDs do not collide after deletion");
    }
    std::remove(path.c_str());
    std::remove((path + "-journal").c_str());
}

} // namespace

int main() {
    test_money();
    test_balance();
    test_budget();
    test_database();

    if (failures != 0) {
        std::cerr << failures << " test(s) failed.\n";
        return 1;
    }

    std::cout << "All CampusPocket core tests passed.\n";
    return 0;
}
