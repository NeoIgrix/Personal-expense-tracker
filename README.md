
# Personal Expense Tracker (C++ CLI)

A command-line personal finance tracker ported to C++ from a Python prototype.
It uses SQLite for local storage and provides features to add, list, edit, delete transactions, set/view budgets, get monthly summaries, and export CSVs.

## Features
- Add expenses and incomes (date, amount, category, description)
- List entries with optional filters (date range, category, type)
- Edit or delete entries by ID
- Monthly summary and breakdown by category
- Set and view monthly budgets per category
- Export data to CSV
- Data stored locally in `expenses.db` (SQLite)

## Build Instructions
Ensure you have `g++` and `sqlite3` development headers installed.

On Debian/Ubuntu:
```bash
sudo apt update
sudo apt install build-essential libsqlite3-dev
```

Build:
```bash
g++ expense_tracker.cpp -o expense_tracker -lsqlite3 -std=c++17
```

Run:
```bash
./expense_tracker
```

## Notes
- The C++ version depends on the `sqlite3` C library. On some systems you might need to link with `-lsqlite3` explicitly as shown above.
- The repo intentionally uses standard library only (plus SQLite) for portability.
- If you want to include a screenshot, add it to the repository and update README.md.

## License
MIT
