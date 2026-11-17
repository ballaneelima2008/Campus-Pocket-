#include "campuspocket/database.hpp"
#include <sqlite3.h>
#include <limits>
#include <stdexcept>
#include <string>

namespace campuspocket {
namespace {
void check_sqlite(int result, sqlite3* db, const std::string& action) {
    if (result != SQLITE_OK && result != SQLITE_DONE && result != SQLITE_ROW) {
        throw std::runtime_error(action + ": " + sqlite3_errmsg(db));
    }
}
class Statement {
public:
    Statement(sqlite3* db, const char* sql) : db_(db) {
        check_sqlite(sqlite3_prepare_v2(db, sql, -1, &stmt_, nullptr), db, "Prepare SQL");
    }
    ~Statement() { if (stmt_) sqlite3_finalize(stmt_); }
    sqlite3_stmt* get() const { return stmt_; }
private:
    sqlite3* db_;
    sqlite3_stmt* stmt_ = nullptr;
};
std::string column_text(sqlite3_stmt* stmt, int column) {
    const auto* value = sqlite3_column_text(stmt, column);
    return value ? reinterpret_cast<const char*>(value) : "";
}
}

struct Database::Impl { sqlite3* connection = nullptr; };

Database::Database(const std::string& filename) : impl_(std::make_unique<Impl>()), filename_(filename) {
    const int result = sqlite3_open(filename.c_str(), &impl_->connection);
    if (result != SQLITE_OK) {
        std::string message = impl_->connection ? sqlite3_errmsg(impl_->connection) : "unknown error";
        if (impl_->connection) sqlite3_close(impl_->connection);
        impl_->connection = nullptr;
        throw std::runtime_error("Cannot open database: " + message);
    }
    sqlite3_busy_timeout(impl_->connection, 5000);
    sqlite3_exec(impl_->connection, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr);
    initialize();
}
Database::~Database() { if (impl_ && impl_->connection) sqlite3_close(impl_->connection); }

void Database::initialize() {
    const char* sql = R"SQL(
        CREATE TABLE IF NOT EXISTS transactions (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            transaction_code TEXT UNIQUE,
            description TEXT NOT NULL CHECK(length(trim(description)) > 0),
            category TEXT NOT NULL CHECK(length(trim(category)) > 0),
            type TEXT NOT NULL CHECK(type IN ('INCOME','EXPENSE')),
            amount_paise INTEGER NOT NULL CHECK(amount_paise > 0),
            created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
        );
        CREATE TABLE IF NOT EXISTS category_budgets (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            category TEXT NOT NULL CHECK(length(trim(category)) > 0),
            month INTEGER NOT NULL CHECK(month BETWEEN 1 AND 12),
            year INTEGER NOT NULL CHECK(year >= 2000),
            amount_paise INTEGER NOT NULL CHECK(amount_paise > 0),
            UNIQUE(category, month, year)
        );

        CREATE INDEX IF NOT EXISTS idx_transactions_category ON transactions(category);
        CREATE INDEX IF NOT EXISTS idx_transactions_created_at ON transactions(created_at);
    )SQL";
    char* error = nullptr;
    int result = sqlite3_exec(impl_->connection, sql, nullptr, nullptr, &error);
    if (result != SQLITE_OK) {
        std::string message = error ? error : sqlite3_errmsg(impl_->connection);
        sqlite3_free(error);
        throw std::runtime_error("Database initialization failed: " + message);
    }
}


void Database::save_category_budget(const CategoryBudget& budget) {
    if (budget.category.empty() ||
        budget.category.find_first_not_of(" \t\r\n") == std::string::npos) {
        throw std::invalid_argument("Budget category cannot be empty.");
    }

    if (budget.month < 1 || budget.month > 12) {
        throw std::invalid_argument("Month must be between 1 and 12.");
    }

    if (budget.year < 2000) {
        throw std::invalid_argument("Year must be at least 2000.");
    }

    if (budget.amount <= Money::from_paise(0)) {
        throw std::invalid_argument("Budget amount must be greater than zero.");
    }

    sqlite3* db = impl_->connection;

    Statement statement(db, R"SQL(
        INSERT INTO category_budgets(category, month, year, amount_paise)
        VALUES(?, ?, ?, ?)
        ON CONFLICT(category, month, year)
        DO UPDATE SET amount_paise = excluded.amount_paise;
    )SQL");

    sqlite3_bind_text(statement.get(), 1, budget.category.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(statement.get(), 2, budget.month);
    sqlite3_bind_int(statement.get(), 3, budget.year);
    sqlite3_bind_int64(statement.get(), 4, budget.amount.paise());

    check_sqlite(sqlite3_step(statement.get()), db, "Save category budget");
}

std::string Database::save_transaction(const Transaction& transaction) {
    if (transaction.description.empty() || transaction.description.find_first_not_of(" \t\r\n") == std::string::npos)
        throw std::invalid_argument("Transaction description cannot be empty.");
    if (transaction.category.empty() || transaction.category.find_first_not_of(" \t\r\n") == std::string::npos)
        throw std::invalid_argument("Transaction category cannot be empty.");
    if (transaction.amount <= Money::from_paise(0))
        throw std::invalid_argument("Transaction amount must be greater than zero.");

    sqlite3* db = impl_->connection;
    check_sqlite(sqlite3_exec(db, "BEGIN IMMEDIATE;", nullptr, nullptr, nullptr), db, "Begin transaction");
    try {
        Statement insert(db, "INSERT INTO transactions(transaction_code,description,category,type,amount_paise) VALUES('PENDING',?,?,?,?);");
        sqlite3_bind_text(insert.get(), 1, transaction.description.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(insert.get(), 2, transaction.category.c_str(), -1, SQLITE_TRANSIENT);
        const char* type = transaction.type == TransactionType::Income ? "INCOME" : "EXPENSE";
        sqlite3_bind_text(insert.get(), 3, type, -1, SQLITE_STATIC);
        sqlite3_bind_int64(insert.get(), 4, transaction.amount.paise());
        check_sqlite(sqlite3_step(insert.get()), db, "Insert transaction");
        const sqlite3_int64 row_id = sqlite3_last_insert_rowid(db);
        const std::string code = "TX-" + std::to_string(row_id);
        Statement update(db, "UPDATE transactions SET transaction_code=? WHERE id=?;");
        sqlite3_bind_text(update.get(), 1, code.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int64(update.get(), 2, row_id);
        check_sqlite(sqlite3_step(update.get()), db, "Assign transaction ID");
        check_sqlite(sqlite3_exec(db, "COMMIT;", nullptr, nullptr, nullptr), db, "Commit transaction");
        return code;
    } catch (...) {
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        throw;
    }
}

std::vector<Transaction> Database::list_transactions() const {
    std::vector<Transaction> transactions;
    Statement query(impl_->connection, "SELECT transaction_code,description,category,type,amount_paise FROM transactions ORDER BY id;");
    int result;
    while ((result = sqlite3_step(query.get())) == SQLITE_ROW) {
        const std::string type = column_text(query.get(), 3);
        const auto paise = sqlite3_column_int64(query.get(), 4);
        transactions.push_back({column_text(query.get(), 0), column_text(query.get(), 1),
            column_text(query.get(), 2), type == "INCOME" ? TransactionType::Income : TransactionType::Expense,
            Money::from_paise(paise)});
    }
    if (result != SQLITE_DONE) check_sqlite(result, impl_->connection, "Read transactions");
    return transactions;
}

bool Database::delete_transaction(const std::string& id) {
    Statement statement(impl_->connection, "DELETE FROM transactions WHERE transaction_code=?;");
    sqlite3_bind_text(statement.get(), 1, id.c_str(), -1, SQLITE_TRANSIENT);
    check_sqlite(sqlite3_step(statement.get()), impl_->connection, "Delete transaction");
    return sqlite3_changes(impl_->connection) > 0;
}


std::vector<CategoryBudgetSummary>
Database::list_category_budget_summaries(int month, int year) const {
    if (month < 1 || month > 12) {
        throw std::invalid_argument("Month must be between 1 and 12.");
    }

    if (year < 2000) {
        throw std::invalid_argument("Year must be at least 2000.");
    }

    std::vector<CategoryBudgetSummary> summaries;

    Statement query(impl_->connection, R"SQL(
        SELECT
            b.category,
            b.month,
            b.year,
            b.amount_paise,
            COALESCE(SUM(t.amount_paise), 0)
        FROM category_budgets b
        LEFT JOIN transactions t
            ON t.category = b.category
            AND t.type = 'EXPENSE'
            AND strftime(
                '%m',
                datetime(t.created_at, '+5 hours', '+30 minutes')
            ) = printf('%02d', b.month)
            AND strftime(
                '%Y',
                datetime(t.created_at, '+5 hours', '+30 minutes')
            ) = CAST(b.year AS TEXT)
        WHERE b.month = ? AND b.year = ?
        GROUP BY b.id
        ORDER BY b.category;
    )SQL");

    sqlite3_bind_int(query.get(), 1, month);
    sqlite3_bind_int(query.get(), 2, year);

    int result;

    while ((result = sqlite3_step(query.get())) == SQLITE_ROW) {
        const std::string category = column_text(query.get(), 0);
        const int budget_month = sqlite3_column_int(query.get(), 1);
        const int budget_year = sqlite3_column_int(query.get(), 2);

        const auto budget_paise = sqlite3_column_int64(query.get(), 3);
        const auto spent_paise = sqlite3_column_int64(query.get(), 4);

        Money budget_amount = Money::from_paise(budget_paise);
        Money spent = Money::from_paise(spent_paise);
        Money remaining = budget_amount - spent;

        const long double percentage =
            static_cast<long double>(spent_paise) * 100.0L /
            static_cast<long double>(budget_paise);

        int percentage_used =
            percentage >= std::numeric_limits<int>::max()
                ? std::numeric_limits<int>::max()
                : static_cast<int>(percentage);

        CategoryBudget budget{
            category,
            budget_month,
            budget_year,
            budget_amount
        };

        summaries.push_back({
            budget,
            spent,
            remaining,
            percentage_used,
            spent_paise > budget_paise
        });
    }

    if (result != SQLITE_DONE) {
        check_sqlite(result, impl_->connection, "Read category budget summaries");
    }

    return summaries;
}

std::string Database::filename() const { return filename_; }
} // namespace campuspocket
