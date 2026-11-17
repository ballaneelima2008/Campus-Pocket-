# CampusPocket

**A full-stack personal budgeting application built for students.**

CampusPocket helps students track their income, manage expenses, monitor category-wise budgets, and understand their monthly spending through a dashboard.

The application combines a C++17 backend, SQLite database, and React frontend. It also includes a standalone command-line interface.

## Features

### Financial Management
- Record income and expenses.
- Store transactions persistently using SQLite.
- Generate stable transaction IDs.
- Delete transactions using their IDs.
- Calculate the current balance from transaction records.
- Use integer paise for accurate currency calculations.

### Budget Management
- Create monthly category budgets.
- Monitor spending against category limits.
- View monthly financial summaries.
- Track income, expenses, and net balance.
- Calculate daily safe-to-spend estimates using the budgeting functionality.

### Dashboard
- React-based user interface.
- Visual financial summaries.
- Category-wise spending information.
- Charts powered by Recharts.
- Responsive frontend styling.

### Additional Features
- Standalone C++ command-line application.
- REST API for frontend-backend communication.
- SQLite persistence.
- Automated C++ tests.

## Technology Stack

| Component | Technology |
|---|---|
| Frontend | React 19 |
| Programming Language | TypeScript |
| Frontend Build Tool | Vite |
| Charts | Recharts |
| Icons | Lucide React |
| Backend | C++17 |
| HTTP Server | cpp-httplib |
| Database | SQLite |
| Build System | CMake |
| Testing | CTest |

## Architecture

```text
                 CampusPocket
                      |
          +-----------+-----------+
          |                       |
     React Frontend          C++ Backend
     TypeScript              REST API
     Vite                    cpp-httplib
          |                       |
          |       HTTP            |
          +-----------------------+
                      |
                      v
                 SQLite Database
                      |
                      v
               Persistent Records
```

The frontend communicates with the backend through REST API endpoints. The backend handles financial operations and stores transaction and budget information in SQLite.

## Project Structure

```text
CampusPocket/
|
|-- campuspocket-frontend/
|   |-- public/
|   |-- src/
|   |   |-- App.tsx
|   |   |-- App.css
|   |   |-- index.css
|   |   |-- main.tsx
|   |-- package.json
|   |-- vite.config.ts
|
|-- include/
|   |-- campuspocket/
|       |-- budget.hpp
|       |-- category_budget.hpp
|       |-- database.hpp
|       |-- money.hpp
|       |-- transaction.hpp
|
|-- src/
|   |-- api.cpp
|   |-- budget.cpp
|   |-- database.cpp
|   |-- main.cpp
|   |-- money.cpp
|   |-- transaction.cpp
|
|-- tests/
|   |-- test_core.cpp
|
|-- third_party/
|   |-- cpp-httplib/
|
|-- CMakeLists.txt
|-- README.md
|-- .gitignore
```

## Requirements

- C++17-compatible compiler
- CMake 3.16 or newer
- SQLite3 development library
- Node.js and npm
- Git

### Install dependencies on Ubuntu / WSL

```bash
sudo apt update
sudo apt install build-essential cmake sqlite3 libsqlite3-dev
```

Install Node.js and npm if they are not already available.

## Getting Started

### 1. Clone the repository

```bash
git clone <YOUR-GITHUB-REPOSITORY-URL>
cd CampusPocket
```

Replace the placeholder with your actual repository URL.

### 2. Build the C++ backend

From the project root:

```bash
cmake -S . -B build
cmake --build build -j2
```

### 3. Run automated tests

```bash
ctest --test-dir build --output-on-failure
```

### 4. Start the backend API

From the project root:

```bash
./build/campuspocket_api
```

The API listens on:

```text
http://localhost:8080
```

The default SQLite database is created in the current working directory.

### 5. Start the React frontend

Open a second terminal and navigate to the frontend directory:

```bash
cd campuspocket-frontend
```

Install dependencies:

```bash
npm install
```

Start the development server:

```bash
npm run dev
```

Open the local URL printed by Vite in your browser.

The Vite development server proxies `/api` requests to the backend at `http://localhost:8080`.

## REST API

The backend exposes the following endpoints:

| Method | Endpoint | Description |
|---|---|---|
| GET | `/api/health` | Check API health |
| GET | `/api/transactions` | Retrieve transactions |
| POST | `/api/transactions` | Create a transaction |
| DELETE | `/api/transactions/:id` | Delete a transaction |
| GET | `/api/summary` | Retrieve financial summary |
| GET | `/api/category-budgets` | Retrieve category budgets |
| POST | `/api/category-budgets` | Create or manage category budgets |

The API uses HTTP requests and JSON responses to communicate with the React frontend.

## Command-Line Application

CampusPocket also includes a standalone CLI application.

Build it using:

```bash
cmake --build build -j2
```

Run it using:

```bash
./build/campuspocket
```

The CLI supports:

1. Add income.
2. Add expenses.
3. View transactions and balance.
4. Calculate a daily safe-to-spend estimate.
5. Delete transactions by ID.
6. View spending summaries.
7. Exit.

## Testing

Run the automated test suite:

```bash
ctest --test-dir build --output-on-failure
```

The C++ tests cover core financial calculations, money handling, input validation, database persistence, transaction IDs, and deletion.

## Financial Design

CampusPocket uses integer paise instead of floating-point arithmetic for currency calculations.

For example:

```text
₹125.50 = 12550 paise
```

This avoids common floating-point precision problems when handling money.

The balance is calculated from recorded transactions instead of being independently modified.

## Limitations

- CampusPocket is designed as a local, single-user application.
- It does not connect to bank accounts.
- It does not provide cloud synchronization.
- The SQLite database is not encrypted by default.
- Safe-to-spend calculations are estimates, not financial advice.

Keep the database in a private directory and avoid committing personal financial records.

## Version History

**Version 0.1**
- Fixed-precision money handling.
- Income and expense model.
- Balance calculations.
- Budget planning.
- Initial automated tests.

**Version 0.2**
- SQLite persistence.
- Stable transaction IDs.
- Transaction deletion.
- Category spending summaries.
- C++ REST API.
- React frontend.
- Category budget management.
- Expanded automated tests.

---

**CampusPocket | Student Financial Management**
