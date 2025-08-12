#include <bits/stdc++.h>
#include <sqlite3.h>

using namespace std;

/*
 * Personal Expense Tracker (CLI) - C++ version
 Author: Daksh Chaudhary (ported)
 License: MIT

 Build:
   g++ expense_tracker.cpp -o expense_tracker -lsqlite3 -std=c++17

 Usage:
   ./expense_tracker
*/

using namespace std;

const string DB_PATH = "expenses.db";
const string DATE_FMT = "%Y-%m-%d"; // ISO format

// Helper: execute SQL without results
bool exec_sql(sqlite3* db, const string &sql) {
    char *err = nullptr;
    int rc = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &err);
    if (rc != SQLITE_OK) {
        if (err) {
            cerr << "SQL error: " << err << endl;
            sqlite3_free(err);
        }
        return false;
    }
    return true;
}

void init_db(sqlite3* db) {
    string sql1 = R"SQL(
        CREATE TABLE IF NOT EXISTS expenses (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            date TEXT NOT NULL,
            amount REAL NOT NULL,
            category TEXT NOT NULL,
            description TEXT,
            type TEXT NOT NULL CHECK (type IN ('expense','income'))
        );
    )SQL";
    string sql2 = R"SQL(
        CREATE TABLE IF NOT EXISTS category_budgets (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            category TEXT UNIQUE NOT NULL,
            monthly_budget REAL NOT NULL
        );
    )SQL";
    exec_sql(db, sql1);
    exec_sql(db, sql2);
}

string today_str() {
    time_t t = time(nullptr);
    tm *lt = localtime(&t);
    char buf[64];
    strftime(buf, sizeof(buf), "%Y-%m-%d", lt);
    return string(buf);
}

string input_nonempty(const string &prompt) {
    string v;
    while (true) {
        cout << prompt;
        if (!getline(cin, v)) return "";
        // trim
        while (!v.empty() && isspace((unsigned char)v.back())) v.pop_back();
        size_t i = 0; while (i < v.size() && isspace((unsigned char)v[i])) i++;
        if (i>0) v = v.substr(i);
        if (!v.empty()) return v;
        cout << "Value cannot be empty.\n";
    }
}

string input_date(const string &prompt, bool default_today=true) {
    while (true) {
        cout << prompt;
        if (default_today) cout << " (YYYY-MM-DD) [today]: ";
        else cout << " (YYYY-MM-DD): ";
        string raw;
        if (!getline(cin, raw)) return "";
        if (raw.empty() && default_today) return today_str();
        // very basic format check YYYY-MM-DD
        if (raw.size() == 10 && raw[4]=='-' && raw[7]=='-') return raw;
        cout << "Invalid date format. Use YYYY-MM-DD.\n";
    }
}

double input_amount(const string &prompt) {
    while (true) {
        cout << prompt;
        string raw;
        if (!getline(cin, raw)) return 0.0;
        try {
            double v = stod(raw);
            if (v <= 0) { cout << "Amount must be positive.\n"; continue; }
            return v;
        } catch (...) {
            cout << "Enter a valid number.\n";
        }
    }
}

string input_type(const string &prompt) {
    while (true) {
        cout << prompt << " [expense/income]: ";
        string raw;
        if (!getline(cin, raw)) return "expense";
        for (auto &c: raw) c = tolower(c);
        if (raw=="expense" || raw=="income") return raw;
        cout << "Type must be 'expense' or 'income'.\n";
    }
}

void add_expense(sqlite3* db, const string &date_str, double amount, const string &category, const string &description, const string &typ) {
    const char *sql = "INSERT INTO expenses (date, amount, category, description, type) VALUES (?, ?, ?, ?, ?);";
    sqlite3_stmt *stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        cerr << "Prepare failed: " << sqlite3_errmsg(db) << endl;
        return;
    }
    sqlite3_bind_text(stmt, 1, date_str.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, 2, amount);
    sqlite3_bind_text(stmt, 3, category.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, description.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, typ.c_str(), -1, SQLITE_TRANSIENT);
    if (sqlite3_step(stmt) != SQLITE_DONE) {
        cerr << "Insert failed: " << sqlite3_errmsg(db) << endl;
    } else {
        cout << "Entry added.\n";
    }
    sqlite3_finalize(stmt);
}

vector<tuple<int,string,double,string,string,string>> fetch_expenses(sqlite3* db, const string &date_from="", const string &date_to="", const string &category="", const string &typ="") {
    string query = "SELECT id, date, amount, category, description, type FROM expenses WHERE 1=1";
    if (!date_from.empty()) query += " AND date >= ?";
    if (!date_to.empty()) query += " AND date <= ?";
    if (!category.empty()) query += " AND category = ?";
    if (!typ.empty()) query += " AND type = ?";
    query += " ORDER BY date DESC, id DESC;";
    sqlite3_stmt *stmt = nullptr;
    if (sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        cerr << "Prepare failed: " << sqlite3_errmsg(db) << endl;
        return {};
    }
    int idx = 1;
    if (!date_from.empty()) sqlite3_bind_text(stmt, idx++, date_from.c_str(), -1, SQLITE_TRANSIENT);
    if (!date_to.empty()) sqlite3_bind_text(stmt, idx++, date_to.c_str(), -1, SQLITE_TRANSIENT);
    if (!category.empty()) sqlite3_bind_text(stmt, idx++, category.c_str(), -1, SQLITE_TRANSIENT);
    if (!typ.empty()) sqlite3_bind_text(stmt, idx++, typ.c_str(), -1, SQLITE_TRANSIENT);

    vector<tuple<int,string,double,string,string,string>> rows;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        int id = sqlite3_column_int(stmt, 0);
        const char* d = (const char*)sqlite3_column_text(stmt, 1);
        double amt = sqlite3_column_double(stmt, 2);
        const char* cat = (const char*)sqlite3_column_text(stmt, 3);
        const char* desc = (const char*)sqlite3_column_text(stmt, 4);
        const char* t = (const char*)sqlite3_column_text(stmt, 5);
        rows.emplace_back(id, d?string(d):string(""), amt, cat?string(cat):string(""), desc?string(desc):string(""), t?string(t):string(""));
    }
    sqlite3_finalize(stmt);
    return rows;
}

void list_expenses(sqlite3* db, const string &date_from="", const string &date_to="", const string &category="", const string &typ="") {
    auto rows = fetch_expenses(db, date_from, date_to, category, typ);
    if (rows.empty()) { cout << "No entries found.\n"; return; }
    cout << left << setw(4) << "ID" << " " << setw(10) << "Date" << " " << setw(7) << "Type" << " " << right << setw(10) << "Amount" << "  " << left << setw(15) << "Category" << "  Description\n";
    cout << string(80, '-') << "\n";
    for (auto &r: rows) {
        int id; string d, cat, desc, t; double amt;
        tie(id,d,amt,cat,desc,t) = r;
        cout << left << setw(4) << id << " " << setw(10) << d << " " << setw(7) << t << " " << right << setw(10) << fixed << setprecision(2) << amt << "  " << left << setw(15) << cat << "  " << desc << "\n";
    }
}

void delete_expense(sqlite3* db, int entry_id) {
    const char *sql = "DELETE FROM expenses WHERE id = ?;";
    sqlite3_stmt *stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        cerr << "Prepare failed: " << sqlite3_errmsg(db) << endl; return;
    }
    sqlite3_bind_int(stmt, 1, entry_id);
    if (sqlite3_step(stmt) != SQLITE_DONE) {
        cerr << "Delete failed: " << sqlite3_errmsg(db) << endl;
    } else {
        if (sqlite3_changes(db) == 0) cout << "No entry with that ID.\n"; else cout << "Entry deleted.\n";
    }
    sqlite3_finalize(stmt);
}

void edit_expense(sqlite3* db, int entry_id, const string &date_str="", double amount=-1, const string &category="", const string &description="", const string &typ="") {
    vector<string> fields;
    if (!date_str.empty()) fields.push_back("date = ?");
    if (amount >= 0) fields.push_back("amount = ?");
    if (!category.empty()) fields.push_back("category = ?");
    if (!description.empty()) fields.push_back("description = ?");
    if (!typ.empty()) fields.push_back("type = ?");
    if (fields.empty()) { cout << "Nothing to update.\n"; return; }
    string sql = "UPDATE expenses SET " + accumulate(next(fields.begin()), fields.end(), fields[0], [](string a, string b){ return a + ", " + b; }) + " WHERE id = ?;";
    sqlite3_stmt *stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) { cerr << "Prepare failed: " << sqlite3_errmsg(db) << endl; return; }
    int idx = 1;
    if (!date_str.empty()) sqlite3_bind_text(stmt, idx++, date_str.c_str(), -1, SQLITE_TRANSIENT);
    if (amount >= 0) sqlite3_bind_double(stmt, idx++, amount);
    if (!category.empty()) sqlite3_bind_text(stmt, idx++, category.c_str(), -1, SQLITE_TRANSIENT);
    if (!description.empty()) sqlite3_bind_text(stmt, idx++, description.c_str(), -1, SQLITE_TRANSIENT);
    if (!typ.empty()) sqlite3_bind_text(stmt, idx++, typ.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, idx++, entry_id);
    if (sqlite3_step(stmt) != SQLITE_DONE) { cerr << "Update failed: " << sqlite3_errmsg(db) << endl; }
    else { if (sqlite3_changes(db) == 0) cout << "No entry with that ID.\n"; else cout << "Entry updated.\n"; }
    sqlite3_finalize(stmt);
}

// Helpers for month bounds
bool is_leap(int y){ return (y%4==0 && y%100!=0) || (y%400==0); }
int days_in_month(int y, int m){
    static int md[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (m==2) return md[1] + (is_leap(y)?1:0);
    return md[m-1];
}

pair<string,string> month_bounds(const string &yyyy_mm) {
    // expecting "YYYY-MM"
    int y = stoi(yyyy_mm.substr(0,4));
    int m = stoi(yyyy_mm.substr(5,2));
    string start = yyyy_mm + "-01";
    int ny = y + (m==12?1:0);
    int nm = (m==12?1:m+1);
    int last_day = days_in_month(y,m);
    string end = yyyy_mm + "-" + (last_day<10? "0"+to_string(last_day): to_string(last_day));
    return {start, end};
}

void summary_month(sqlite3* db, const string &yyyy_mm) {
    auto p = month_bounds(yyyy_mm);
    const char *sql_tot = "SELECT type, SUM(amount) FROM expenses WHERE date BETWEEN ? AND ? GROUP BY type;";
    sqlite3_stmt *stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql_tot, -1, &stmt, nullptr) != SQLITE_OK) { cerr << "Prepare failed: " << sqlite3_errmsg(db) << endl; return; }
    sqlite3_bind_text(stmt, 1, p.first.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, p.second.c_str(), -1, SQLITE_TRANSIENT);
    double income = 0.0, expense = 0.0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char* t = (const char*)sqlite3_column_text(stmt,0);
        double s = sqlite3_column_double(stmt,1);
        if (t && string(t)=="income") income = s;
        else if (t && string(t)=="expense") expense = s;
    }
    sqlite3_finalize(stmt);

    const char *sql_cat = "SELECT category, type, SUM(amount) FROM expenses WHERE date BETWEEN ? AND ? GROUP BY category, type ORDER BY category;";
    if (sqlite3_prepare_v2(db, sql_cat, -1, &stmt, nullptr) != SQLITE_OK) { cerr << "Prepare failed: " << sqlite3_errmsg(db) << endl; return; }
    sqlite3_bind_text(stmt, 1, p.first.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, p.second.c_str(), -1, SQLITE_TRANSIENT);
    map<string, pair<double,double>> catmap; // cat -> (income, expense)
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char* cat = (const char*)sqlite3_column_text(stmt,0);
        const char* t = (const char*)sqlite3_column_text(stmt,1);
        double s = sqlite3_column_double(stmt,2);
        string category = cat?string(cat):string("");
        if (t && string(t)=="income") catmap[category].first = s; else catmap[category].second = s;
    }
    sqlite3_finalize(stmt);

    double net = income - expense;
    cout << "Summary for " << yyyy_mm << "\n";
    cout << "- Total income:  " << fixed << setprecision(2) << income << "\n";
    cout << "- Total expense: " << fixed << setprecision(2) << expense << "\n";
    cout << "- Net:           " << fixed << setprecision(2) << net << "\n\n";
    cout << "By category:\n";
    if (catmap.empty()) { cout << "  No data.\n"; return; }
    for (auto &kv: catmap) {
        double inc = kv.second.first;
        double exp = kv.second.second;
        double netc = inc - exp;
        cout << "  - " << kv.first << ": income " << fixed << setprecision(2) << inc << ", expense " << exp << ", net " << netc << "\n";
    }
}

void set_budget(sqlite3* db, const string &category, double monthly_budget) {
    const char *sql = "INSERT INTO category_budgets (category, monthly_budget) VALUES (?, ?) ON CONFLICT(category) DO UPDATE SET monthly_budget=excluded.monthly_budget;";
    sqlite3_stmt *stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) { cerr << "Prepare failed: " << sqlite3_errmsg(db) << endl; return; }
    sqlite3_bind_text(stmt, 1, category.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, 2, monthly_budget);
    if (sqlite3_step(stmt) != SQLITE_DONE) cerr << "Set budget failed: " << sqlite3_errmsg(db) << endl; else cout << "Budget set: " << category << " = " << fixed << setprecision(2) << monthly_budget << "\n";
    sqlite3_finalize(stmt);
}

void view_budgets(sqlite3* db, const string &yyyy_mm="") {
    string ym = yyyy_mm.empty() ? string( [&](){ time_t t=time(nullptr); tm*lt=localtime(&t); char b[8]; strftime(b,8,"%Y-%m",lt); return string(b);} )() : yyyy_mm;
    auto p = month_bounds(ym);
    const char *sql_bud = "SELECT category, monthly_budget FROM category_budgets ORDER BY category;";
    sqlite3_stmt *stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql_bud, -1, &stmt, nullptr) != SQLITE_OK) { cerr << "Prepare failed: " << sqlite3_errmsg(db) << endl; return; }
    vector<pair<string,double>> budgets;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char* cat = (const char*)sqlite3_column_text(stmt,0);
        double bud = sqlite3_column_double(stmt,1);
        budgets.emplace_back(cat?string(cat):string(""), bud);
    }
    sqlite3_finalize(stmt);
    if (budgets.empty()) { cout << "No budgets set.\n"; return; }

    const char *sql_spent = "SELECT category, SUM(amount) FROM expenses WHERE type='expense' AND date BETWEEN ? AND ? GROUP BY category;";
    if (sqlite3_prepare_v2(db, sql_spent, -1, &stmt, nullptr) != SQLITE_OK) { cerr << "Prepare failed: " << sqlite3_errmsg(db) << endl; return; }
    sqlite3_bind_text(stmt, 1, p.first.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, p.second.c_str(), -1, SQLITE_TRANSIENT);
    map<string,double> spent;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char* cat = (const char*)sqlite3_column_text(stmt,0);
        double s = sqlite3_column_double(stmt,1);
        spent[cat?string(cat):string("")] = s;
    }
    sqlite3_finalize(stmt);

    cout << "Budgets for " << ym << "\n";
    cout << left << setw(15) << "Category" << " " << right << setw(10) << "Budget" << " " << setw(10) << "Spent" << " " << setw(12) << "Remaining" << " " << setw(8) << "% Used\n";
    cout << string(65,'-') << "\n";
    for (auto &b: budgets) {
        string cat = b.first; double bud = b.second;
        double s = spent.count(cat)?spent[cat]:0.0;
        double rem = bud - s;
        double pct = (bud>0? (s/bud*100.0):0.0);
        cout << left << setw(15) << cat << " " << right << setw(10) << fixed << setprecision(2) << bud << " " << setw(10) << s << " " << setw(12) << rem << " " << setw(7) << fixed << setprecision(1) << pct << "%\n";
    }
}

void export_csv(sqlite3* db, const string &path, const string &date_from="", const string &date_to="", const string &category="", const string &typ="") {
    auto rows = fetch_expenses(db, date_from, date_to, category, typ);
    ofstream ofs(path);
    ofs << "id,date,type,amount,category,description\n";
    for (auto &r: rows) {
        int id; string d, cat, desc, t; double amt;
        tie(id,d,amt,cat,desc,t) = r;
        // escape quotes
        auto esc = [](const string &s)->string {
            string out;
            for (char c: s) {
                if (c=='"') out += "\"\""; else out += c;
            }
            return out;
        };
        ofs << id << "," << d << "," << t << "," << fixed << setprecision(2) << amt << ",\"" << esc(cat) << "\",\"" << esc(desc) << "\"\n";
    }
    cout << "Exported " << rows.size() << " rows to " << path << "\n";
}

void prompt_add(sqlite3* db) {
    cout << "Add new entry\n";
    string d = input_date("Date");
    string t = input_type("Type");
    double amt = input_amount("Amount: ");
    string cat = input_nonempty("Category: ");
    cout << "Description (optional): ";
    string desc; getline(cin, desc);
    add_expense(db, d, amt, cat, desc, t);
}

void prompt_list(sqlite3* db) {
    cout << "List entries (press Enter to skip a filter)\n";
    cout << "From date (YYYY-MM-DD): ";
    string df; getline(cin, df);
    if (df.empty()) df = "";
    cout << "To date (YYYY-MM-DD): ";
    string dt; getline(cin, dt);
    if (dt.empty()) dt = "";
    cout << "Category: ";
    string cat; getline(cin, cat);
    if (cat.empty()) cat = "";
    cout << "Type [expense/income]: ";
    string typ; getline(cin, typ);
    if (typ.empty()) typ = "";
    list_expenses(db, df, dt, cat, typ);
}

void prompt_delete(sqlite3* db) {
    cout << "Enter ID to delete: ";
    string s; getline(cin, s);
    try {
        int id = stoi(s);
        delete_expense(db, id);
    } catch (...) { cout << "Invalid ID.\n"; }
}

void prompt_edit(sqlite3* db) {
    cout << "Enter ID to edit: ";
    string s; getline(cin, s);
    int id = 0;
    try { id = stoi(s); } catch (...) { cout << "Invalid ID.\n"; return; }
    // fetch current
    auto rows = fetch_expenses(db, "", "", "", "");
    bool found=false;
    string d; double amt=0; string cat, desc, typ;
    for (auto &r: rows) {
        int rid; string rd, rcat, rdesc, rt; double ramt;
        tie(rid, rd, ramt, rcat, rdesc, rt) = r;
        if (rid==id) { found=true; d=rd; amt=ramt; cat=rcat; desc=rdesc; typ=rt; break; }
    }
    if (!found) { cout << "No entry with that ID.\n"; return; }
    cout << "Leave field empty to keep current value.\n";
    cout << "Date [" << d << "]: ";
    string nd; getline(cin, nd); if (nd.empty()) nd=d;
    cout << "Type [" << typ << "]: ";
    string nt; getline(cin, nt); if (nt.empty()) nt=typ;
    if (nt!="expense" && nt!="income") { cout << "Invalid type.\n"; return; }
    cout << "Amount [" << amt << "]: ";
    string na_raw; getline(cin, na_raw);
    double na = amt;
    if (!na_raw.empty()) {
        try { na = stod(na_raw); if (na<=0) throw 0; } catch(...) { cout << "Invalid amount.\n"; return; }
    }
    cout << "Category [" << cat << "]: ";
    string ncat; getline(cin, ncat); if (ncat.empty()) ncat=cat;
    cout << "Description [" << desc << "]: ";
    string ndesc; getline(cin, ndesc); if (ndesc.empty()) ndesc=desc;
    edit_expense(db, id, nd, na, ncat, ndesc, nt);
}

void prompt_summary(sqlite3* db) {
    time_t t = time(nullptr); tm*lt = localtime(&t); char b[8]; strftime(b,8,"%Y-%m",lt);
    string def = b;
    cout << "Enter month (YYYY-MM) [" << def << "]: ";
    string ym; getline(cin, ym); if (ym.empty()) ym = def;
    summary_month(db, ym);
}

void prompt_budget_set(sqlite3* db) {
    string cat = input_nonempty("Category: ");
    double amt = input_amount("Monthly budget amount: ");
    set_budget(db, cat, amt);
}

void prompt_budgets_view(sqlite3* db) {
    time_t t = time(nullptr); tm*lt = localtime(&t); char b[8]; strftime(b,8,"%Y-%m",lt);
    string def = b;
    cout << "Enter month (YYYY-MM) [" << def << "]: ";
    string ym; getline(cin, ym); if (ym.empty()) ym = def;
    view_budgets(db, ym);
}

void prompt_export(sqlite3* db) {
    cout << "Export to CSV (press Enter to skip a filter)\n";
    cout << "Output file (e.g., expenses.csv): ";
    string path; getline(cin, path); if (path.empty()) { cout << "Output file required.\n"; return; }
    cout << "From date (YYYY-MM-DD): ";
    string df; getline(cin, df);
    cout << "To date (YYYY-MM-DD): ";
    string dt; getline(cin, dt);
    cout << "Category: ";
    string cat; getline(cin, cat);
    cout << "Type [expense/income]: ";
    string typ; getline(cin, typ);
    export_csv(db, path, df, dt, cat, typ);
}

int main() {
    sqlite3* db = nullptr;
    if (sqlite3_open(DB_PATH.c_str(), &db) != SQLITE_OK) {
        cerr << "Cannot open database: " << sqlite3_errmsg(db) << endl;
        return 1;
    }
    init_db(db);
    map<string, pair<string,function<void(sqlite3*)>>> actions = {
        {"1", {"Add entry", prompt_add}},
        {"2", {"List entries", prompt_list}},
        {"3", {"Edit entry", prompt_edit}},
        {"4", {"Delete entry", prompt_delete}},
        {"5", {"Monthly summary", prompt_summary}},
        {"6", {"Set category budget", prompt_budget_set}},
        {"7", {"View budgets", prompt_budgets_view}},
        {"8", {"Export to CSV", prompt_export}},
        {"9", {"Quit", nullptr}},
    };
    while (true) {
        cout << "\n=== Personal Expense Tracker ===\n";
        for (auto &kv: actions) cout << kv.first << ". " << kv.second.first << "\n";
        cout << "Choose an option: ";
        string choice; getline(cin, choice);
        if (choice=="9") { cout << "Goodbye!\n"; break; }
        auto it = actions.find(choice);
        if (it!=actions.end() && it->second.second) {
            try { it->second.second(db); } catch (...) { cout << "Operation cancelled or failed.\n"; }
        } else cout << "Invalid option.\n";
    }
    sqlite3_close(db);
    return 0;
}
