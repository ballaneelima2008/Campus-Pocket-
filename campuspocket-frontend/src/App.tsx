import { useMemo, useState } from "react";
import { useEffect, useMemo, useState } from "react";

type Transaction = {
  id: string;
  title: string;
  category: string;
  date: string;
  amount: number;
  type: "Income" | "Expense";
};
const [transactions, setTransactions] = useState(initialTransactions);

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

const [summary, setSummary] = useState({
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

    const transactionsData = await transactionsResponse.json();
    const summaryData = await summaryResponse.json();

    const loadedTransactions: Transaction[] =
      transactionsData.transactions.map((item: {
        id: string;
        description: string;
        category: string;
        type: "INCOME" | "EXPENSE";
        amountPaise: number;
      }) => ({
        id: item.id,
        title: item.description,
        category: item.category,
        date: "Date unavailable",
        amount: item.amountPaise / 100,
        type: item.type === "INCOME" ? "Income" : "Expense",
      }));

    setTransactions(loadedTransactions);
    setSummary(summaryData);
  } catch (err) {
    setError(
      err instanceof Error ? err.message : "An unexpected error occurred."
    );
  } finally {
    setLoading(false);
  }
}

useEffect(() => {
  void loadData();
}, []);

const income = summary.incomePaise / 100;
const expenses = summary.expensesPaise / 100;
const balance = summary.balancePaise / 100;

const spending = Object.values(
  transactions
    .filter((t) => t.type === "Expense")
    .reduce<Record<string, { name: string; value: number; color: string }>>(
      (groups, transaction) => {
        const colors: Record<string, string> = {
          Food: "#8b7cff",
          Education: "#58b8a7",
          Transport: "#f1b85b",
          Shopping: "#f28a9b",
          Housing: "#8da4c7",
          Other: "#a0a0a0",
        };

        if (!groups[transaction.category]) {
          groups[transaction.category] = {
            name: transaction.category,
            value: 0,
            color: colors[transaction.category] ?? "#8da4c7",
          };
        }

        groups[transaction.category].value += transaction.amount;
        return groups;
      },
      {}
    )
);

async function addTransaction(e: React.FormEvent<HTMLFormElement>) {
  e.preventDefault();

  const value = Number(amount);

  if (
    !title.trim() ||
    !Number.isFinite(value) ||
    value <= 0 ||
    !Number.isSafeInteger(Math.round(value * 100))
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
        amountPaise: Math.round(value * 100),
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
      err instanceof Error ? err.message : "Could not save transaction."
    );
  } finally {
    setSaving(false);
  }
}

async function deleteTransaction(id: string) {
  if (!window.confirm("Delete this transaction permanently?")) return;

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
      err instanceof Error ? err.message : "Could not delete transaction."
    );
  }
}