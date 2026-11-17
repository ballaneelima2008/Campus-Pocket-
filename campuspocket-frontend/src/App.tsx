import { useEffect, useMemo, useState } from "react";
import type { FormEvent } from "react";
import {
  LayoutDashboard,
  ReceiptText,
  PiggyBank,
  Settings,
  ChevronDown,
  Bell,
  Sparkles,
  Plus,
  Wallet,
  TrendingUp,
  TrendingDown,
  Search,
  Download,
  Trash2,
  ArrowUpRight,
  ArrowDownRight,
  X,
} from "lucide-react";

import {
  ResponsiveContainer,
  BarChart,
  Bar,
  XAxis,
  YAxis,
  CartesianGrid,
  Tooltip,
  PieChart,
  Pie,
  Cell,
} from "recharts";

import "./App.css";

type Transaction = {
  id: string;
  title: string;
  category: string;
  date: string;
  amount: number;
  type: "Income" | "Expense";
};

type Summary = {
  incomePaise: number;
  expensesPaise: number;
  balancePaise: number;
};

type ApiTransaction = {
  id: string;
  description: string;
  category: string;
  type: "INCOME" | "EXPENSE";
  amountPaise: number;
};
type CategoryBudget = {
  category: string;
  budgetPaise: number;
  spentPaise: number;
  remainingPaise: number;
  percentageUsed: number;
  overBudget: boolean;
};

type BudgetResponse = {
  month: number;
  year: number;
  budgets: CategoryBudget[];
};

const categoryColors: Record<string, string> = {
  Food: "#8b7cff",
  Education: "#58b8a7",
  Transport: "#f1b85b",
  Shopping: "#f28a9b",
  Housing: "#8da4c7",
  Other: "#a0a0a0",
};

const formatMoney = (amount: number) =>
  new Intl.NumberFormat("en-IN", {
    style: "currency",
    currency: "INR",
    maximumFractionDigits: 2,
  }).format(amount);

function App() {
  const [transactions, setTransactions] = useState<Transaction[]>([]);
  const [search, setSearch] = useState("");
  const [filter, setFilter] = useState("All");
  const [showForm, setShowForm] = useState(false);
  const [title, setTitle] = useState("");
  const [amount, setAmount] = useState("");
  const [category, setCategory] = useState("Food");
  const [type, setType] = useState<"Income" | "Expense">("Expense");
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState("");
  const [saving, setSaving] = useState(false);

  const currentDate = new Date();

const [budgetMonth, setBudgetMonth] = useState(
  currentDate.getMonth() + 1
);

const [budgetYear, setBudgetYear] = useState(
  currentDate.getFullYear()
);

const [budgets, setBudgets] = useState<CategoryBudget[]>([]);
const [budgetCategory, setBudgetCategory] = useState("Food");
const [budgetAmount, setBudgetAmount] = useState("");
const [budgetLoading, setBudgetLoading] = useState(false);
const [budgetSaving, setBudgetSaving] = useState(false);
  const [summary, setSummary] = useState<Summary>({
    incomePaise: 0,
    expensesPaise: 0,
    balancePaise: 0,
  });

  async function loadData() {


setError("");

    try {
      const [transactionsResponse, summaryResponse] = await Promise.all([
        fetch("/api/transactions"),
        fetch("/api/summary"),
      ]);

      if (!transactionsResponse.ok || !summaryResponse.ok) {
        throw new Error("Could not load data from the CampusPocket API.");
      }

      const transactionsData: {
        transactions: ApiTransaction[];
      } = await transactionsResponse.json();

      const summaryData: Summary = await summaryResponse.json();

      const loadedTransactions = transactionsData.transactions.map(
        (item) => ({
          id: item.id,
          title: item.description,
          category: item.category,
          date: "Date unavailable",
          amount: item.amountPaise / 100,
          type: item.type === "INCOME" ? "Income" as const : "Expense" as const,
        })
      );

      setTransactions(loadedTransactions);
      setSummary(summaryData);
    } catch (err) {
      setError(
        err instanceof Error
          ? err.message
          : "An unexpected error occurred."
      );
    } finally {
      setLoading(false);
    }
  }

  useEffect(() => {
    void loadData();
  }, []);
  async function loadBudgets() {
  setBudgetLoading(true);

  try {
    const response = await fetch(
      `/api/category-budgets?month=${budgetMonth}&year=${budgetYear}`
    );

    if (!response.ok) {
      throw new Error("Could not load category budgets.");
    }

    const data: BudgetResponse = await response.json();

    setBudgets(data.budgets);
  } catch (err) {
    setError(
      err instanceof Error
        ? err.message
        : "Could not load category budgets."
    );
  } finally {
    setBudgetLoading(false);
  }
}
useEffect(() => {
  void loadBudgets();
}, [budgetMonth, budgetYear]);
async function saveCategoryBudget(e: FormEvent<HTMLFormElement>) {
  e.preventDefault();

  const value = Number(budgetAmount);
  const amountPaise = Math.round(value * 100);

  if (
    !Number.isFinite(value) ||
    value <= 0 ||
    !Number.isSafeInteger(amountPaise)
  ) {
    setError("Enter a valid budget amount greater than zero.");
    return;
  }

  setBudgetSaving(true);
  setError("");

  try {
    const response = await fetch("/api/category-budgets", {
      method: "POST",
      headers: {
        "Content-Type": "application/json",
      },
      body: JSON.stringify({
        category: budgetCategory,
        month: budgetMonth,
        year: budgetYear,
        amountPaise,
      }),
    });

    const result = await response.json();

    if (!response.ok) {
      throw new Error(result.error ?? "Could not save category budget.");
    }

    await loadBudgets();
    setBudgetAmount("");
  } catch (err) {
    setError(
      err instanceof Error
        ? err.message
        : "Could not save category budget."
    );
  } finally {
    setBudgetSaving(false);
  }
}

  const income = summary.incomePaise / 100;
  const expenses = summary.expensesPaise / 100;
  const balance = summary.balancePaise / 100;

  const spending = useMemo(() => {
    const groups: Record<
      string,
      { name: string; value: number; color: string }
    > = {};

    transactions
      .filter((transaction) => transaction.type === "Expense")
      .forEach((transaction) => {
        if (!groups[transaction.category]) {
          groups[transaction.category] = {
            name: transaction.category,
            value: 0,
            color: categoryColors[transaction.category] ?? "#8da4c7",
          };
        }

        groups[transaction.category].value += transaction.amount;
      });

    return Object.values(groups);
  }, [transactions]);

  const filteredTransactions = useMemo(() => {
    return transactions.filter((transaction) => {
      const matchesSearch =
        transaction.title.toLowerCase().includes(search.toLowerCase()) ||
        transaction.category.toLowerCase().includes(search.toLowerCase());

      const matchesFilter =
        filter === "All" || transaction.type === filter;

      return matchesSearch && matchesFilter;
    });
  }, [transactions, search, filter]);

  async function addTransaction(e: FormEvent<HTMLFormElement>) {
    e.preventDefault();

    const value = Number(amount);
    const amountPaise = Math.round(value * 100);

    if (
      !title.trim() ||
      !Number.isFinite(value) ||
      value <= 0 ||
      !Number.isSafeInteger(amountPaise)
    ) {
      setError("Enter a valid amount greater than zero.");
      return;
    }

    setSaving(true);
    setError("");

    try {
      const response = await fetch("/api/transactions", {
        method: "POST",
        headers: {
          "Content-Type": "application/json",
        },
        body: JSON.stringify({
          description: title.trim(),
          category: type === "Income" ? "Income" : category,
          type: type === "Income" ? "INCOME" : "EXPENSE",
          amountPaise,
        }),
      });

      const result = await response.json();

      if (!response.ok) {
        throw new Error(result.error ?? "Could not save transaction.");
      }

      await loadData();

      setTitle("");
      setAmount("");
      setCategory("Food");
      setType("Expense");
      setShowForm(false);
    } catch (err) {
      setError(
        err instanceof Error
          ? err.message
          : "Could not save transaction."
      );
    } finally {
      setSaving(false);
    }
  }

  async function deleteTransaction(id: string) {
    if (!window.confirm("Delete this transaction permanently?")) {
      return;
    }

    setError("");

    try {
      const response = await fetch(
        `/api/transactions/${encodeURIComponent(id)}`,
        { method: "DELETE" }
      );

      const result = await response.json();

      if (!response.ok) {
        throw new Error(result.error ?? "Could not delete transaction.");
      }

      await loadData();
    } catch (err) {
      setError(
        err instanceof Error
          ? err.message
          : "Could not delete transaction."
      );
    }
  }

  function exportTransactions() {
    const headers = ["ID", "Description", "Category", "Type", "Amount"];

    const rows = filteredTransactions.map((transaction) => [
      transaction.id,
      transaction.title,
      transaction.category,
      transaction.type,
      transaction.amount.toFixed(2),
    ]);

    const csv = [headers, ...rows]
      .map((row) =>
        row.map((value) => `"${String(value).replace(/"/g, '""')}"`).join(",")
      )
      .join("\n");

    const blob = new Blob([csv], {
      type: "text/csv;charset=utf-8;",
    });

    const url = URL.createObjectURL(blob);
    const link = document.createElement("a");

    link.href = url;
    link.download = "campuspocket-transactions.csv";
    link.click();

    URL.revokeObjectURL(url);
  }

  const chartData = [
    { name: "Income", amount: income },
    { name: "Expenses", amount: expenses },
  ];

  const today = new Date().toLocaleDateString("en-IN", {
    day: "numeric",
    month: "short",
    year: "numeric",
  });

  return (
    <div className="app-shell">
      <aside className="sidebar">
        <div className="brand">
          <div className="brand-mark">
            <Wallet size={21} />
          </div>
          <span>
            Campus<span className="brand-accent">Pocket</span>
            <small>PERSONAL FINANCE</small>
          </span>
        </div>

        <p className="side-label">MENU</p>

        <nav className="side-nav">
          <a href="#" className="nav-item active">
            <LayoutDashboard size={18} />
            Dashboard
          </a>

          <a href="#transactions" className="nav-item">
            <ReceiptText size={18} />
            Transactions
          </a>

          <a href="#budgets" className="nav-item">
            <PiggyBank size={18} />
            Budgets

          </a>
        </nav>

        <p className="side-label tools-label">PREFERENCES</p>

        <nav className="side-nav">
          <a href="#" className="nav-item">
            <Settings size={18} />
            Settings
          </a>
        </nav>

        <div className="sidebar-bottom">
          <div className="tip-card">
            <div className="tip-icon">
              <Sparkles size={16} />
            </div>
            <strong>Small steps matter!</strong>
            <p>Track your spending regularly and build better money habits.</p>
          </div>

          <div className="profile">
            <div className="avatar">CP</div>
            <div>
              <strong>CampusPocket</strong>
              <small>Personal account</small>
            </div>
            <ChevronDown size={15} />
          </div>
        </div>
      </aside>

      <main className="main-content">
        <header className="topbar">
          <div className="breadcrumb">
            Pages <span>/</span> <strong>Dashboard</strong>
          </div>

          <div className="top-actions">
            <span className="date-label">{today}</span>
            <button className="icon-button" aria-label="Notifications">
              <Bell size={17} />
              <i />
            </button>
            <div className="avatar top-avatar">CP</div>
          </div>
        </header>

        <div className="page-content">
          <section className="welcome-row">
            <div>
              <div className="eyebrow">
                <span className="live-dot" />
                YOUR FINANCIAL OVERVIEW
              </div>
              <h1>
                Welcome to <span>CampusPocket.</span>
              </h1>
              <p className="subtitle">
                Here's what's happening with your money.
              </p>
            </div>

            <button
              className="primary-button"
              onClick={() => setShowForm(true)}
            >
              <Plus size={16} />
              Add transaction
            </button>
          </section>

          {error && (
            <div
              role="alert"
              style={{
                padding: "12px 15px",
                marginBottom: "16px",
                borderRadius: "8px",
                background: "#fff0ed",
                color: "#bd554a",
                fontSize: "12px",
              }}
            >
              {error}
            </div>
          )}

          <section className="summary-grid">
            <div className="summary-card balance-card">
              <div className="card-top">
                Total balance
                <span className="metric-icon balance-icon">
                  <Wallet size={18} />
                </span>
              </div>
              <div className="metric-value">{formatMoney(balance)}</div>
              <div className="metric-foot">
                <span className="positive-pill">
                  <ArrowUpRight size={13} />
                  Current balance
                </span>
                <span className="muted">All transactions</span>
              </div>
              <div className="balance-decoration decoration-one" />
              <div className="balance-decoration decoration-two" />
            </div>

            <div className="summary-card">
              <div className="card-top">
                Total income
                <span className="metric-icon income-icon">
                  <TrendingUp size={18} />
                </span>
              </div>
              <div className="metric-value">{formatMoney(income)}</div>
              <div className="metric-foot">
                <span className="metric-caption">
                  <ArrowUpRight size={12} /> Money received
                </span>
                <span className="muted">All time</span>
              </div>
            </div>

            <div className="summary-card">
              <div className="card-top">
                Total expenses
                <span className="metric-icon expense-icon">
                  <TrendingDown size={18} />
                </span>
              </div>
              <div className="metric-value">{formatMoney(expenses)}</div>
              <div className="metric-foot">
                <span className="expense-caption">
                  <ArrowDownRight size={12} /> Money spent
                </span>
                <span className="muted">All time</span>
              </div>
            </div>
          </section>

          <section className="analytics-grid">
            <div className="panel">
              <div className="panel-heading">
                <div>
                  <h2>Income vs Expenses</h2>
                  <p>Overview of your recorded transactions</p>
                </div>
                <span className="period-pill">All time</span>
              </div>

              <div className="chart-legend">
                <span>
                  <i className="legend-income" /> Income
                </span>
                <span>
                  <i className="legend-expense" /> Expenses
                </span>
              </div>

              <div className="trend-chart">
                <ResponsiveContainer width="100%" height="100%">
                  <BarChart
                    data={chartData}
                    margin={{ top: 15, right: 10, left: 5, bottom: 5 }}
                  >
                    <CartesianGrid strokeDasharray="3 3" vertical={false} />
                    <XAxis dataKey="name" tickLine={false} axisLine={false} />
                    <YAxis
                      tickLine={false}
                      axisLine={false}
                      tickFormatter={(value: number) => `₹${value}`}
                    />
                    <Tooltip
                      formatter={(value) => formatMoney(Number(value))}
                    />
                    <Bar
                      dataKey="amount"
                      fill="#7865e9"
                      radius={[6, 6, 0, 0]}
                      maxBarSize={65}
                    />
                  </BarChart>
                </ResponsiveContainer>
              </div>
            </div>

            <div className="panel category-panel">
              <div className="panel-heading">
                <div>
                  <h2>Spending by category</h2>
                  <p>Where your money goes</p>
                </div>
              </div>

              <div className="donut-wrap">
                {spending.length > 0 ? (
                  <ResponsiveContainer width="100%" height="100%">
                    <PieChart>
                      <Pie
                        data={spending}
                        dataKey="value"
                        nameKey="name"
                        innerRadius={55}
                        outerRadius={78}
                        paddingAngle={4}
                      >
                        {spending.map((item) => (
                          <Cell key={item.name} fill={item.color} />
                        ))}
                      </Pie>
                      <Tooltip
                        formatter={(value) => formatMoney(Number(value))}
                      />
                    </PieChart>
                  </ResponsiveContainer>
                ) : (
                  <div className="empty-state">
                    No expense data yet.
                  </div>
                )}

                <div className="donut-center">
                  <span>Total spent</span>
                  <strong>{formatMoney(expenses)}</strong>
                </div>
              </div>

              <div className="category-legend">
                {spending.map((item) => (
                  <div className="category-row" key={item.name}>
                    <span>
                      <i style={{ background: item.color }} />
                      {item.name}
                    </span>
                    <strong>{formatMoney(item.value)}</strong>
                  </div>
                ))}

                {spending.length === 0 && (
                  <div className="category-row">
                    <span>No categories to display</span>
                  </div>
                )}
              </div>
            </div>
          </section>
          <section className="panel budgets-panel" id="budgets">
  <div className="panel-heading">
    <div>
      <h2>Monthly Category Budgets</h2>
      <p>Set spending limits and track your expenses.</p>
    </div>

    <input
      type="month"
      value={`${budgetYear}-${String(budgetMonth).padStart(2, "0")}`}
      onChange={(e) => {
        const [year, month] = e.target.value.split("-");
        setBudgetYear(Number(year));
        setBudgetMonth(Number(month));
      }}
    />
  </div>

  <form onSubmit={saveCategoryBudget} className="budget-form">
    <label>
      Category
      <select
        value={budgetCategory}
        onChange={(e) => setBudgetCategory(e.target.value)}
      >
        <option>Food</option>
        <option>Education</option>
        <option>Transport</option>
        <option>Shopping</option>
        <option>Housing</option>
        <option>Other</option>
      </select>
    </label>

    <label>
      Monthly limit (₹)
      <input
        type="number"
        min="0.01"
        step="0.01"
        placeholder="e.g. 5000"
        value={budgetAmount}
        onChange={(e) => setBudgetAmount(e.target.value)}
        required
      />
    </label>

    <button
      type="submit"
      className="primary-button"
      disabled={budgetSaving}
    >
      <Plus size={15} />
      {budgetSaving ? "Saving..." : "Save Budget"}
    </button>
  </form>

  {budgetLoading ? (
    <div className="empty-state">Loading budgets...</div>
  ) : budgets.length === 0 ? (
    <div className="empty-state">
      No budgets set for this month.
    </div>
  ) : (
    <div className="budget-list">
      {budgets.map((budget) => (
        <div className="budget-card" key={budget.category}>
          <div className="budget-card-top">
            <strong>{budget.category}</strong>

            <span
              className={
                budget.overBudget ? "budget-danger" : "budget-status"
              }
            >
              {budget.overBudget ? "Over budget" : "Within budget"}
            </span>
          </div>

          <div className="budget-amounts">
            <span>
              Spent: {formatMoney(budget.spentPaise / 100)}
            </span>
            <span>
              Limit: {formatMoney(budget.budgetPaise / 100)}
            </span>
          </div>

          <div className="budget-progress">
            <div
              className={
                budget.overBudget
                  ? "budget-progress-fill over"
                  : "budget-progress-fill"
              }
              style={{
                width: `${Math.min(budget.percentageUsed, 100)}%`,
              }}
            />
          </div>

          <div className="budget-card-bottom">
            <span>{budget.percentageUsed}% used</span>

            <strong>
              {budget.remainingPaise >= 0
                ? `${formatMoney(budget.remainingPaise / 100)} remaining`
                : `${formatMoney(Math.abs(budget.remainingPaise) / 100)} over`}
            </strong>
          </div>
        </div>
      ))}
    </div>
  )}
</section>
          <section className="panel transactions-panel" id="transactions">
            <div className="panel-heading transactions-heading">
              <div>
                <h2>Recent transactions</h2>
                <p>Manage your income and expenses</p>
              </div>

              <button
                className="export-button"
                onClick={exportTransactions}
              >
                <Download size={14} />
                Export CSV
              </button>
            </div>

            <div className="table-toolbar">
              <label className="search-box">
                <Search size={15} />
                <input
                  type="search"
                  placeholder="Search transactions..."
                  value={search}
                  onChange={(e) => setSearch(e.target.value)}
                />
              </label>

              <div className="filter-buttons">
                {["All", "Income", "Expense"].map((item) => (
                  <button
                    key={item}
                    className={filter === item ? "filter-active" : ""}
                    onClick={() => setFilter(item)}
                  >
                    {item}
                  </button>
                ))}
              </div>
            </div>

            <div className="table-scroll">
              <table>
                <thead>
                  <tr>
                    <th>TRANSACTION</th>
                    <th>CATEGORY</th>
                    <th>DATE</th>
                    <th>TYPE</th>
                    <th>AMOUNT</th>
                    <th>ACTION</th>
                  </tr>
                </thead>

                <tbody>
                  {loading ? (
                    <tr>
                      <td colSpan={6} className="empty-state">
                        Loading transactions...
                      </td>
                    </tr>
                  ) : filteredTransactions.length === 0 ? (
                    <tr>
                      <td colSpan={6} className="empty-state">
                        No transactions found.
                      </td>
                    </tr>
                  ) : (
                    filteredTransactions.map((transaction) => (
                      <tr key={transaction.id}>
                        <td>
                          <div className="transaction-name">
                            <span
                              className={`transaction-icon ${
                                transaction.type === "Income"
                                  ? "transaction-income"
                                  : ""
                              }`}
                            >
                              {transaction.type === "Income" ? (
                                <TrendingUp size={16} />
                              ) : (
                                <TrendingDown size={16} />
                              )}
                            </span>
                            <strong>{transaction.title}</strong>
                          </div>
                        </td>

                        <td>
                          <span className="category-tag">
                            {transaction.category}
                          </span>
                        </td>

                        <td className="date-cell">{transaction.date}</td>

                        <td>
                          <span
                            className={`type-tag ${
                              transaction.type === "Income"
                                ? "type-income"
                                : "type-expense"
                            }`}
                          >
                            {transaction.type}
                          </span>
                        </td>

                        <td
                          className={`amount-cell ${
                            transaction.type === "Income"
                              ? "amount-positive"
                              : ""
                          }`}
                        >
                          {transaction.type === "Income" ? "+" : "-"}
                          {formatMoney(transaction.amount)}
                        </td>

                        <td>
                          <button
                            className="subtle-icon"
                            aria-label={`Delete ${transaction.title}`}
                            onClick={() =>
                              void deleteTransaction(transaction.id)
                            }
                          >
                            <Trash2 size={14} />
                          </button>
                        </td>
                      </tr>
                    ))
                  )}
                </tbody>
              </table>
            </div>

            <div className="table-footer">
              <span>
                Showing <strong>{filteredTransactions.length}</strong> of{" "}
                <strong>{transactions.length}</strong> transactions
              </span>
              <span>
                Live data <span className="live-dot" />
              </span>
            </div>
          </section>

          <footer className="page-footer">
            <span>© 2026 CampusPocket. All rights reserved.</span>
            <span>
              Made for smarter student finances{" "}
              <span className="footer-heart">♥</span>
            </span>
          </footer>
        </div>
      </main>

      {showForm && (
        <div
          className="modal-backdrop"
          onMouseDown={(e) => {
            if (e.target === e.currentTarget) {
              setShowForm(false);
            }
          }}
        >
          <div className="transaction-modal">
            <div className="modal-heading">
              <div>
                <h2>Add transaction</h2>
                <p>Record your income or expense.</p>
              </div>

              <button
                className="subtle-icon"
                aria-label="Close form"
                onClick={() => setShowForm(false)}
              >
                <X size={17} />
              </button>
            </div>

            <form onSubmit={addTransaction}>
              <label>
                Description
                <input
                  type="text"
                  placeholder="e.g. Lunch, Books, Scholarship"
                  value={title}
                  onChange={(e) => setTitle(e.target.value)}
                  required
                />
              </label>

              <label>
                Amount (₹)
                <input
                  type="number"
                  placeholder="0.00"
                  min="0.01"
                  step="0.01"
                  value={amount}
                  onChange={(e) => setAmount(e.target.value)}
                  required
                />
              </label>

              <label>
                Transaction type
                <select
                  value={type}
                  onChange={(e) =>
                    setType(e.target.value as "Income" | "Expense")
                  }
                >
                  <option value="Expense">Expense</option>
                  <option value="Income">Income</option>
                </select>
              </label>

              {type === "Expense" && (
                <label>
                  Category
                  <select
                    value={category}
                    onChange={(e) => setCategory(e.target.value)}
                  >
                    <option>Food</option>
                    <option>Education</option>
                    <option>Transport</option>
                    <option>Shopping</option>
                    <option>Housing</option>
                    <option>Other</option>
                  </select>
                </label>
              )}

              <div className="modal-actions">
                <button
                  type="button"
                  className="cancel-button"
                  onClick={() => setShowForm(false)}
                >
                  Cancel
                </button>

                <button
                  type="submit"
                  className="primary-button"
                  disabled={saving}
                >
                  {saving ? "Saving..." : "Save transaction"}
                </button>
              </div>
            </form>
          </div>
        </div>
      )}
    </div>
  );
}

export default App;
