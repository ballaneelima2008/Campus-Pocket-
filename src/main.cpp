#include "campuspocket/budget.hpp"
#include "campuspocket/database.hpp"
#include "campuspocket/money.hpp"
#include "campuspocket/transaction.hpp"

#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

using campuspocket::BudgetPlan;
using campuspocket::Database;
using campuspocket::Money;
using campuspocket::Transaction;
using campuspocket::TransactionType;

namespace {
Money ask_money(const std::string& prompt, bool allow_zero = false) {
    while (true) {
        std::cout << prompt;
        std::string input;
        if (!std::getline(std::cin, input)) throw std::runtime_error("Input ended.");
        try {
            Money amount = Money::parse(input);
            if (amount < Money::from_paise(0) || (!allow_zero && amount == Money::from_paise(0))) {
                std::cout << (allow_zero ? "Enter zero or a positive amount.\n" : "Enter an amount greater than zero.\n");
                continue;
            }
            return amount;
        } catch (const std::exception& error) {
            std::cout << "Invalid amount: " << error.what() << '\n';
        }
    }
}

long long ask_days() {
    while (true) {
        std::cout << "Days until next allowance (must be > 0): ";
        std::string input;
        if (!std::getline(std::cin, input)) throw std::runtime_error("Input ended.");
        try {
            std::size_t used = 0;
            long long days = std::stoll(input, &used);
            if (used == input.size() && days > 0) return days;
        } catch (const std::exception&) {}
        std::cout << "Enter a whole number greater than zero.\n";
    }
}

std::string ask_nonempty(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        std::string value;
        if (!std::getline(std::cin, value)) throw std::runtime_error("Input ended.");
        if (value.find_first_not_of(" \t\r\n") != std::string::npos) return value;
        std::cout << "This field cannot be empty.\n";
    }
}

Money balance_of(const std::vector<Transaction>& transactions) {
    return campuspocket::calculate_balance(Money::from_paise(0), transactions);
}

void show_menu() {
    std::cout << "\n========== CampusPocket v0.2 =========="
              << "\n1. Add income"
              << "\n2. Add expense"
              << "\n3. View transactions and balance"
              << "\n4. Calculate safe-to-spend budget"
              << "\n5. Delete a transaction"
              << "\n6. View spending report"
              << "\n7. Exit"
              << "\nChoose an option: ";
}

void show_transactions(const std::vector<Transaction>& transactions) {
    std::cout << "\n--- Transaction history ---\n";
    if (transactions.empty()) std::cout << "No transactions recorded yet.\n";
    for (const auto& transaction : transactions) {
        const char* type = transaction.type == TransactionType::Income ? "INCOME" : "EXPENSE";
        std::cout << transaction.id << " | " << type << " | " << transaction.category
                  << " | " << transaction.description << " | " << transaction.amount.to_string() << '\n';
    }
    std::cout << "Current balance: " << balance_of(transactions).to_string() << '\n';
}

void show_report(const std::vector<Transaction>& transactions) {
    Money income = Money::from_paise(0);
    Money expenses = Money::from_paise(0);
    std::map<std::string, Money> by_category;
    for (const auto& transaction : transactions) {
        if (transaction.type == TransactionType::Income) income = income + transaction.amount;
        else {
            expenses = expenses + transaction.amount;
            auto found = by_category.find(transaction.category);
            if (found == by_category.end()) by_category.emplace(transaction.category, transaction.amount);
            else found->second = found->second + transaction.amount;
        }
    }
    std::cout << "\n--- Financial summary ---\n"
              << "Total income:   " << income.to_string() << '\n'
              << "Total expenses: " << expenses.to_string() << '\n'
              << "Net balance:    " << (income - expenses).to_string() << '\n'
              << "Expense by category:\n";
    if (by_category.empty()) std::cout << "  No expenses recorded.\n";
    for (const auto& entry : by_category)
        std::cout << "  " << entry.first << ": " << entry.second.to_string() << '\n';
}
}

int main(int argc, char* argv[]) {
    const std::string db_file = argc > 1 ? argv[1] : "campuspocket.db";
    try {
        Database database(db_file);
        std::cout << "CampusPocket v0.2\n"
                  << "Student budgeting with persistent local storage.\n"
                  << "Database: " << database.filename() << "\n";
        while (true) {
            show_menu();
            std::string choice;
            if (!std::getline(std::cin, choice)) break;
            try {
                if (choice == "1" || choice == "2") {
                    Transaction transaction;
                    transaction.type = choice == "1" ? TransactionType::Income : TransactionType::Expense;
                    transaction.description = ask_nonempty("Description: ");
                    transaction.category = ask_nonempty("Category (e.g. Food, Travel, Books): ");
                    transaction.amount = ask_money("Amount in rupees (e.g. 125.50): ");
                    transaction.id = database.save_transaction(transaction);
                    std::cout << "Saved " << transaction.id << " to the database.\n";
                } else if (choice == "3") {
                    show_transactions(database.list_transactions());
                } else if (choice == "4") {
                    const Money balance = balance_of(database.list_transactions());
                    std::cout << "Current balance: " << balance.to_string() << '\n';
                    if (balance < Money::from_paise(0)) {
                        std::cout << "Your ledger balance is negative. Record confirmed income or review expenses before planning a daily limit.\n";
                        continue;
                    }
                    const Money reserved = ask_money("Upcoming essential expenses (rupees): ", true);
                    const Money savings = ask_money("Protected savings (rupees): ", true);
                    const long long days = ask_days();
                    const auto result = campuspocket::calculate_budget(BudgetPlan{balance, reserved, savings, days});
                    std::cout << "Uncommitted money: " << result.uncommitted_money.to_string() << '\n';
                    if (result.has_shortfall) {
                        std::cout << "WARNING: commitments exceed the current balance by "
                                  << (Money::from_paise(0) - result.uncommitted_money).to_string() << ".\n";
                    } else {
                        std::cout << "Daily safe-to-spend estimate: " << result.daily_safe_to_spend.to_string() << '\n';
                    }
                    std::cout << "Planning estimate only, not a guarantee of affordability.\n";
                } else if (choice == "5") {
                    const std::string id = ask_nonempty("Transaction ID to delete (e.g. TX-1): ");
                    if (database.delete_transaction(id)) std::cout << "Deleted " << id << ".\n";
                    else std::cout << "No transaction found with ID " << id << ".\n";
                } else if (choice == "6") {
                    show_report(database.list_transactions());
                } else if (choice == "7") {
                    std::cout << "CampusPocket closed. Your data is stored in " << database.filename() << ".\n";
                    break;
                } else {
                    std::cout << "Choose an option from 1 to 7.\n";
                }
            } catch (const std::exception& error) {
                std::cout << "Could not complete operation: " << error.what() << '\n';
            }
        }
    } catch (const std::exception& error) {
        std::cerr << "CampusPocket could not start: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
