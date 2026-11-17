#pragma once

#include "campuspocket/transaction.hpp"
#include "campuspocket/category_budget.hpp"

#include <memory>
#include <string>
#include <vector>

namespace campuspocket {

class Database {
public:
    explicit Database(const std::string& filename = "campuspocket.db");
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    Database(Database&&) = delete;
    Database& operator=(Database&&) = delete;

    void initialize();

    std::string save_transaction(const Transaction& transaction);
    std::vector<Transaction> list_transactions() const;
    bool delete_transaction(const std::string& id);

    void save_category_budget(const CategoryBudget& budget);

    std::vector<CategoryBudgetSummary>
    list_category_budget_summaries(int month, int year) const;

    std::string filename() const;

private:
    struct Impl;

    std::unique_ptr<Impl> impl_;
    std::string filename_;
};

} // namespace campuspocket
