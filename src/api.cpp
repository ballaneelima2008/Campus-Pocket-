
#include "campuspocket/database.hpp"
#include "campuspocket/transaction.hpp"
#include "campuspocket/money.hpp"
#include "httplib.h"
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

using namespace campuspocket;

namespace {

std::string json_escape(const std::string& text) {
    std::string result;

    for (unsigned char ch : text) {
        switch (ch) {
            case '"':  result += "\\\""; break;
            case '\\': result += "\\\\"; break;
            case '\b': result += "\\b"; break;
            case '\f': result += "\\f"; break;
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            default:
                if (ch < 0x20) {
                    const char hex[] = "0123456789abcdef";
                    result += "\\u00";
                    result += hex[(ch >> 4) & 0x0f];
                    result += hex[ch & 0x0f];
                } else {
                    result += static_cast<char>(ch);
                }
        }
    }

    return result;
}

void send_json(httplib::Response& response, const std::string& body,
               int status = 200) {
    response.status = status;
    response.set_content(body, "application/json; charset=utf-8");
}

void send_error(httplib::Response& response, int status,
                const std::string& message) {
    send_json(response,
        "{\"error\":\"" + json_escape(message) + "\"}",
        status);
}

std::string transaction_json(const Transaction& transaction) {
    const std::string type =
        transaction.type == TransactionType::Income ? "INCOME" : "EXPENSE";

    return "{"
        "\"id\":\"" + json_escape(transaction.id) + "\","
        "\"description\":\"" + json_escape(transaction.description) + "\","
        "\"category\":\"" + json_escape(transaction.category) + "\","
        "\"type\":\"" + type + "\","
        "\"amountPaise\":" + std::to_string(transaction.amount.paise()) + ","
        "\"amountRupees\":" + transaction.amount.to_string().substr(4) +
    "}";
}

// Read a JSON string property without accepting arbitrary JSON types.
bool json_string_property(const std::string& body,
                          const std::string& key,
                          std::string& value) {
    const std::string marker = "\"" + key + "\"";
    std::size_t pos = body.find(marker);

    if (pos == std::string::npos) return false;

    pos = body.find(':', pos + marker.size());
    if (pos == std::string::npos) return false;

    ++pos;
    while (pos < body.size() &&
           (body[pos] == ' ' || body[pos] == '\t' ||
            body[pos] == '\r' || body[pos] == '\n')) {
        ++pos;
    }

    if (pos >= body.size() || body[pos] != '"') return false;
    ++pos;

    value.clear();

    while (pos < body.size()) {
        const char ch = body[pos++];

        if (ch == '"') return true;

        if (ch == '\\') {
            if (pos >= body.size()) return false;

            const char escaped = body[pos++];

            switch (escaped) {
                case '"': value += '"'; break;
                case '\\': value += '\\'; break;
                case '/': value += '/'; break;
                case 'b': value += '\b'; break;
                case 'f': value += '\f'; break;
                case 'n': value += '\n'; break;
                case 'r': value += '\r'; break;
                case 't': value += '\t'; break;
                default:
                    // Reject unsupported escape sequences.
                    return false;
            }
        } else {
            if (static_cast<unsigned char>(ch) < 0x20) return false;
            value += ch;
        }
    }

    return false;
}


bool json_integer_property(const std::string& body,
                          const std::string& key,
                          std::int64_t& value) {
    const std::string marker = "\"" + key + "\"";
    std::size_t pos = body.find(marker);

    if (pos == std::string::npos) return false;

    pos = body.find(':', pos + marker.size());
    if (pos == std::string::npos) return false;

    ++pos;

    while (pos < body.size() &&
           (body[pos] == ' ' || body[pos] == '\t' ||
            body[pos] == '\r' || body[pos] == '\n')) {
        ++pos;
    }

    const std::size_t start = pos;

    while (pos < body.size() &&
           body[pos] >= '0' && body[pos] <= '9') {
        ++pos;
    }

    if (start == pos) return false;

    if (pos < body.size() &&
        body[pos] != ',' && body[pos] != '}' &&
        body[pos] != ' ' && body[pos] != '\t' &&
        body[pos] != '\r' && body[pos] != '\n') {
        return false;
    }

    try {
        std::size_t consumed = 0;
        value = std::stoll(body.substr(start, pos - start), &consumed);
        return consumed == pos - start;
    } catch (const std::exception&) {
        return false;
    }
}

bool add_amount(std::int64_t& total, std::int64_t amount) {
    if (amount > 0 &&
        total > std::numeric_limits<std::int64_t>::max() - amount) {
        return false;
    }

    if (amount < 0 &&
        total < std::numeric_limits<std::int64_t>::min() - amount) {
        return false;
    }

    total += amount;
    return true;
}

} // namespace

int main() {
    try {
        // Keep this filename consistent with the CLI database.
        Database database("campuspocket.db");

        httplib::Server server;

        // CORS allows the Vite frontend to call the API.
        server.set_pre_routing_handler(
            [](const httplib::Request&, httplib::Response& response) {
                response.set_header("Access-Control-Allow-Origin",
                                    "http://localhost:5173");
                response.set_header("Access-Control-Allow-Methods",
                                    "GET, POST, DELETE, OPTIONS");
                response.set_header("Access-Control-Allow-Headers",
                                    "Content-Type");

                return httplib::Server::HandlerResponse::Unhandled;
            });

        server.Options(R"(/api/.*)",
            [](const httplib::Request&, httplib::Response& response) {
                response.status = 204;
            });

        server.Get("/api/health",
            [](const httplib::Request&, httplib::Response& response) {
                send_json(response,
                    "{\"status\":\"ok\",\"service\":\"CampusPocket API\"}");
            });

        // GET all transactions.
        server.Get("/api/transactions",
            [&database](const httplib::Request&, httplib::Response& response) {
                try {
                    const auto transactions = database.list_transactions();

                    std::string body = "{\"transactions\":[";
                    bool first = true;

                    for (const auto& transaction : transactions) {
                        if (!first) body += ',';
                        first = false;
                        body += transaction_json(transaction);
                    }

                    body += "]}";
                    send_json(response, body);
                } catch (const std::exception& error) {
                    send_error(response, 500, error.what());
                }
            });

        // POST a transaction.
        // Example:
        // {"description":"Lunch","category":"Food",
        //  "type":"EXPENSE","amountPaise":15000}
        server.Post("/api/transactions",
            [&database](const httplib::Request& request,
                        httplib::Response& response) {
                try {
                    std::string description;
                    std::string category;
                    std::string type;
                    std::string amount_text;

                    if (!json_string_property(
                            request.body, "description", description) ||
                        !json_string_property(
                            request.body, "category", category) ||
                        !json_string_property(
                            request.body, "type", type)) {
                        send_error(response, 400,
                            "description, category, and type must be strings.");
                        return;
                    }

                    // Accept amountPaise as a JSON integer.
                    const std::string marker = "\"amountPaise\"";
                    std::size_t pos = request.body.find(marker);

                    if (pos == std::string::npos) {
                        send_error(response, 400,
                            "amountPaise is required.");
                        return;
                    }

                    pos = request.body.find(':', pos + marker.size());
                    if (pos == std::string::npos) {
                        send_error(response, 400,
                            "Invalid amountPaise.");
                        return;
                    }

                    ++pos;
                    while (pos < request.body.size() &&
                           (request.body[pos] == ' ' ||
                            request.body[pos] == '\t' ||
                            request.body[pos] == '\r' ||
                            request.body[pos] == '\n')) {
                        ++pos;
                    }

                    const std::size_t start = pos;

                    while (pos < request.body.size() &&
                           request.body[pos] >= '0' &&
                           request.body[pos] <= '9') {
                        ++pos;
                    }

                    if (start == pos) {
                        send_error(response, 400,
                            "amountPaise must be a positive integer.");
                        return;
                    }

                    amount_text = request.body.substr(start, pos - start);

                    std::int64_t amount_paise;

                    try {
                        std::size_t consumed = 0;
                        amount_paise = std::stoll(amount_text, &consumed);

                        if (consumed != amount_text.size() ||
                            amount_paise <= 0) {
                            send_error(response, 400,
                                "Amount must be greater than zero.");
                            return;
                        }
                    } catch (const std::exception&) {
                        send_error(response, 400,
                            "Amount is invalid or out of range.");
                        return;
                    }

                    TransactionType transaction_type;

                    if (type == "INCOME") {
                        transaction_type = TransactionType::Income;
                    } else if (type == "EXPENSE") {
                        transaction_type = TransactionType::Expense;
                    } else {
                        send_error(response, 400,
                            "type must be INCOME or EXPENSE.");
                        return;
                    }

                    Transaction transaction{
                        "",
                        description,
                        category,
                        transaction_type,
                        Money::from_paise(amount_paise)
                    };

                    const std::string id =
                        database.save_transaction(transaction);

                    send_json(response,
                        "{\"message\":\"Transaction created\","
                        "\"id\":\"" + json_escape(id) + "\"}",
                        201);
                } catch (const std::invalid_argument& error) {
                    send_error(response, 400, error.what());
                } catch (const std::exception& error) {
                    send_error(response, 500, error.what());
                }
            });

        // DELETE a transaction by ID, for example TX-1.
        server.Delete(R"(/api/transactions/([^/]+))",
            [&database](const httplib::Request& request,
                        httplib::Response& response) {
                try {
                    const std::string id = request.matches[1].str();

                    if (database.delete_transaction(id)) {
                        send_json(response,
                            "{\"message\":\"Transaction deleted\"}");
                    } else {
                        send_error(response, 404,
                            "Transaction not found.");
                    }
                } catch (const std::exception& error) {
                    send_error(response, 500, error.what());
                }
            });

        // Calculate summary from the actual ledger.
        server.Get("/api/summary",
            [&database](const httplib::Request&, httplib::Response& response) {
                try {
                    const auto transactions = database.list_transactions();

                    std::int64_t income = 0;
                    std::int64_t expenses = 0;

                    for (const auto& transaction : transactions) {
                        const std::int64_t amount =
                            transaction.amount.paise();

                        std::int64_t& total =
                            transaction.type == TransactionType::Income
                                ? income : expenses;

                        if (!add_amount(total, amount)) {
                            send_error(response, 500,
                                "Summary amount overflow.");
                            return;
                        }
                    }

                    if (income < std::numeric_limits<std::int64_t>::min()
                                     + expenses) {
                        send_error(response, 500,
                            "Balance amount overflow.");
                        return;
                    }

                    const std::int64_t balance = income - expenses;

                    send_json(response,
                        "{\"incomePaise\":" + std::to_string(income) +
                        ",\"expensesPaise\":" + std::to_string(expenses) +
                        ",\"balancePaise\":" + std::to_string(balance) + "}");
                } catch (const std::exception& error) {
                    send_error(response, 500, error.what());
                }
            });


       // POST: Create or update a monthly category budget.
       server.Post("/api/category-budgets",
           [&database](const httplib::Request& request,
                       httplib::Response& response) {
               try {
                   std::string category;
                   std::int64_t month;
                   std::int64_t year;
                   std::int64_t amount_paise;

                   if (!json_string_property(
                           request.body, "category", category)) {
                       send_error(response, 400,
                           "category must be a string.");
                       return;
                   }

                   if (!json_integer_property(
                           request.body, "month", month) ||
                       !json_integer_property(
                           request.body, "year", year) ||
                       !json_integer_property(
                           request.body, "amountPaise", amount_paise)) {
                       send_error(response, 400,
                           "month, year, and amountPaise must be integers.");
                       return;
                   }

                   if (month < 1 || month > 12 ||
                       year < 2000 ||
                       year > std::numeric_limits<int>::max() ||
                       amount_paise <= 0) {
                       send_error(response, 400,
                           "Invalid month, year, or budget amount.");
                       return;
                   }

                   CategoryBudget budget{
                       category,
                       static_cast<int>(month),
                       static_cast<int>(year),
                       Money::from_paise(amount_paise)
                   };

                   database.save_category_budget(budget);

                   send_json(response,
                       "{\"message\":\"Category budget saved\"}");

               } catch (const std::invalid_argument& error) {
                   send_error(response, 400, error.what());
               } catch (const std::exception& error) {
                   send_error(response, 500, error.what());
               }
           });

       // GET: Retrieve monthly category budget summaries.
       server.Get("/api/category-budgets",
           [&database](const httplib::Request& request,
                       httplib::Response& response) {
               try {
                   if (!request.has_param("month") ||
                       !request.has_param("year")) {
                       send_error(response, 400,
                           "month and year query parameters are required.");
                       return;
                   }

                   const std::string month_text =
                       request.get_param_value("month");
                   const std::string year_text =
                       request.get_param_value("year");

                   std::size_t month_used = 0;
                   std::size_t year_used = 0;

                   const int month = std::stoi(month_text, &month_used);
                   const int year = std::stoi(year_text, &year_used);

                   if (month_used != month_text.size() ||
                       year_used != year_text.size()) {
                       send_error(response, 400,
                           "month and year must be integers.");
                       return;
                   }

                   const auto summaries =
                       database.list_category_budget_summaries(month, year);

                   std::string body =
                       "{\"month\":" + std::to_string(month) +
                       ",\"year\":" + std::to_string(year) +
                       ",\"budgets\":[";

                   bool first = true;

                   for (const auto& summary : summaries) {
                       if (!first) body += ',';
                       first = false;

                       body +=
                           "{\"category\":\"" +
                           json_escape(summary.budget.category) +
                           "\",\"budgetPaise\":" +
                           std::to_string(summary.budget.amount.paise()) +
                           ",\"spentPaise\":" +
                           std::to_string(summary.spent.paise()) +
                           ",\"remainingPaise\":" +
                           std::to_string(summary.remaining.paise()) +
                           ",\"percentageUsed\":" +
                           std::to_string(summary.percentage_used) +
                           ",\"overBudget\":" +
                           (summary.over_budget ? "true" : "false") +
                           "}";
                   }

                   body += "]}";
                   send_json(response, body);

               } catch (const std::invalid_argument& error) {
                   send_error(response, 400, error.what());
               } catch (const std::out_of_range&) {
                   send_error(response, 400,
                       "month or year is out of range.");
               } catch (const std::exception& error) {
                   send_error(response, 500, error.what());
               }
           });

       std::cout << "CampusPocket API starting at http://localhost:8080\n";
        std::cout << "Database: campuspocket.db\n";
        std::cout << "Press Ctrl+C to stop the API.\n";

        if (!server.listen("0.0.0.0", 8080)) {
            std::cerr << "Failed to start API on port 8080.\n";
            return 1;
        }

    } catch (const std::exception& error) {
        std::cerr << "Startup error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
