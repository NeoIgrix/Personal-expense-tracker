/*
 * Personal Expense Tracker (Pure C Version)
 * No Database - Uses text files for storage.
 *
 * Files created: 
 * - expenses.txt (Stores transactions)
 * - budgets.txt  (Stores category budgets)
 *
 * Build:
 * gcc expense_tracker.c -o expense_tracker
 *
 * Usage:
 * ./expense_tracker
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <stdbool.h>

#define EXPENSE_FILE "expenses.txt"
#define BUDGET_FILE "budgets.txt"
#define DELIMITER "|"

// --- Data Structures ---

typedef struct {
    int id;
    char date[16];
    double amount;
    char category[64];
    char description[128];
    char type[16]; // "income" or "expense"
} Expense;

typedef struct {
    char category[64];
    double limit;
} Budget;

// --- Global State (In-Memory Data) ---

Expense *expenses = NULL;
int expense_count = 0;
int expense_capacity = 0;

Budget *budgets = NULL;
int budget_count = 0;
int budget_capacity = 0;

int next_id = 1; // Auto-increment simulator

// --- Helper Functions ---

void trim(char *str) {
    size_t len = strlen(str);
    while (len > 0 && isspace((unsigned char)str[len - 1])) {
        str[len - 1] = '\0';
        len--;
    }
    size_t i = 0;
    while (isspace((unsigned char)str[i])) i++;
    if (i > 0) memmove(str, str + i, len - i + 1);
    // Remove potential newline characters specifically
    char *pos;
    if ((pos = strchr(str, '\n')) != NULL) *pos = '\0';
    if ((pos = strchr(str, '\r')) != NULL) *pos = '\0';
}

void get_input(const char *prompt, char *buffer, size_t size) {
    printf("%s", prompt);
    if (fgets(buffer, size, stdin) != NULL) {
        trim(buffer);
    } else {
        buffer[0] = '\0';
    }
}

// --- Memory Management ---

void add_expense_to_memory(Expense e) {
    if (expense_count == expense_capacity) {
        expense_capacity = (expense_capacity == 0) ? 16 : expense_capacity * 2;
        expenses = (Expense*)realloc(expenses, expense_capacity * sizeof(Expense));
    }
    expenses[expense_count++] = e;
    if (e.id >= next_id) next_id = e.id + 1;
}

void add_budget_to_memory(Budget b) {
    // Check if exists, update if so
    for (int i = 0; i < budget_count; i++) {
        if (strcmp(budgets[i].category, b.category) == 0) {
            budgets[i].limit = b.limit;
            return;
        }
    }
    if (budget_count == budget_capacity) {
        budget_capacity = (budget_capacity == 0) ? 16 : budget_capacity * 2;
        budgets = (Budget*)realloc(budgets, budget_capacity * sizeof(Budget));
    }
    budgets[budget_count++] = b;
}

// --- File I/O ---

void save_expenses() {
    FILE *fp = fopen(EXPENSE_FILE, "w");
    if (!fp) { perror("Error saving expenses"); return; }
    for (int i = 0; i < expense_count; i++) {
        fprintf(fp, "%d|%s|%.2f|%s|%s|%s\n",
            expenses[i].id,
            expenses[i].date,
            expenses[i].amount,
            expenses[i].category,
            expenses[i].description,
            expenses[i].type);
    }
    fclose(fp);
}

void load_expenses() {
    FILE *fp = fopen(EXPENSE_FILE, "r");
    if (!fp) return; // File doesn't exist yet, that's fine

    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        Expense e;
        // Parse using strtok for the delimiter
        char *token = strtok(line, DELIMITER);
        if (!token) continue; e.id = atoi(token);

        token = strtok(NULL, DELIMITER);
        if (!token) continue; strcpy(e.date, token);

        token = strtok(NULL, DELIMITER);
        if (!token) continue; e.amount = atof(token);

        token = strtok(NULL, DELIMITER);
        if (!token) continue; strcpy(e.category, token);

        token = strtok(NULL, DELIMITER);
        if (!token) continue; strcpy(e.description, token);

        token = strtok(NULL, DELIMITER);
        if (!token) continue; strcpy(e.type, token);
        
        trim(e.type); // Clean up trailing newline from file reading
        add_expense_to_memory(e);
    }
    fclose(fp);
}

void save_budgets() {
    FILE *fp = fopen(BUDGET_FILE, "w");
    if (!fp) { perror("Error saving budgets"); return; }
    for (int i = 0; i < budget_count; i++) {
        fprintf(fp, "%s|%.2f\n", budgets[i].category, budgets[i].limit);
    }
    fclose(fp);
}

void load_budgets() {
    FILE *fp = fopen(BUDGET_FILE, "r");
    if (!fp) return;
    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        Budget b;
        char *token = strtok(line, DELIMITER);
        if (!token) continue; strcpy(b.category, token);
        token = strtok(NULL, DELIMITER);
        if (!token) continue; b.limit = atof(token);
        add_budget_to_memory(b);
    }
    fclose(fp);
}

// --- Input Helpers ---

void input_nonempty(const char *prompt, char *out_buf, size_t size) {
    while (true) {
        get_input(prompt, out_buf, size);
        if (strlen(out_buf) > 0) return;
        printf("Value cannot be empty.\n");
    }
}

void input_date(const char *prompt, char *out_buf, bool default_today) {
    time_t t = time(NULL);
    struct tm *lt = localtime(&t);
    char today[16];
    strftime(today, sizeof(today), "%Y-%m-%d", lt);

    char raw[64];
    printf("%s", prompt);
    if (default_today) printf(" (YYYY-MM-DD) [today]: ");
    else printf(" (YYYY-MM-DD): ");
    
    if (fgets(raw, sizeof(raw), stdin) == NULL) {
            strcpy(out_buf, default_today ? today : "");
            return;
    }
    trim(raw);

    if (strlen(raw) == 0) {
        strcpy(out_buf, default_today ? today : "");
    } else {
        // strict length check for pure C simplicity
        if (strlen(raw) == 10 && raw[4] == '-' && raw[7] == '-') {
            strcpy(out_buf, raw);
        } else {
            printf("Invalid format. Using today.\n");
            strcpy(out_buf, today);
        }
    }
}

double input_amount(const char *prompt) {
    char raw[64];
    while (true) {
        get_input(prompt, raw, sizeof(raw));
        char *end;
        double val = strtod(raw, &end);
        if (end != raw && val > 0) return val;
        printf("Amount must be a positive number.\n");
    }
}

void input_type(const char *prompt, char *out_buf) {
    while (true) {
        printf("%s [expense/income]: ", prompt);
        char raw[64];
        if (fgets(raw, sizeof(raw), stdin) == NULL) { strcpy(out_buf, "expense"); return; }
        trim(raw);
        for(int i=0; raw[i]; i++) raw[i] = tolower(raw[i]);
        if (strlen(raw) == 0) { strcpy(out_buf, "expense"); return; }
        if (strcmp(raw, "expense") == 0 || strcmp(raw, "income") == 0) {
            strcpy(out_buf, raw);
            return;
        }
        printf("Must be 'expense' or 'income'.\n");
    }
}

// --- Features ---

void prompt_add() {
    printf("Add new entry\n");
    Expense e;
    e.id = next_id++;
    input_date("Date", e.date, true);
    input_type("Type", e.type);
    e.amount = input_amount("Amount: ");
    input_nonempty("Category: ", e.category, sizeof(e.category));
    printf("Description: ");
    fgets(e.description, sizeof(e.description), stdin); 
    trim(e.description);
    
    add_expense_to_memory(e);
    save_expenses();
    printf("Entry added (ID: %d).\n", e.id);
}

void prompt_list() {
    char filter_cat[64] = "";
    char filter_date[16] = "";
    
    printf("Press Enter to skip filters.\n");
    get_input("Filter Category: ", filter_cat, sizeof(filter_cat));
    
    printf("%-4s %-10s %-8s %10s  %-15s  Description\n", "ID", "Date", "Type", "Amount", "Category");
    printf("--------------------------------------------------------------------------------\n");
    
    bool found = false;
    for (int i = 0; i < expense_count; i++) {
        if (strlen(filter_cat) > 0 && strstr(expenses[i].category, filter_cat) == NULL) continue;
        
        printf("%-4d %-10s %-8s %10.2f  %-15s  %s\n", 
               expenses[i].id, expenses[i].date, expenses[i].type, 
               expenses[i].amount, expenses[i].category, expenses[i].description);
        found = true;
    }
    if (!found) printf("No entries found.\n");
}

void prompt_delete() {
    char s[32];
    get_input("Enter ID to delete: ", s, sizeof(s));
    int id = atoi(s);
    
    int found_idx = -1;
    for (int i = 0; i < expense_count; i++) {
        if (expenses[i].id == id) {
            found_idx = i;
            break;
        }
    }
    
    if (found_idx != -1) {
        // Shift array left
        for (int i = found_idx; i < expense_count - 1; i++) {
            expenses[i] = expenses[i+1];
        }
        expense_count--;
        save_expenses();
        printf("ID %d deleted.\n", id);
    } else {
        printf("ID not found.\n");
    }
}

void prompt_edit() {
    char s[32];
    get_input("Enter ID to edit: ", s, sizeof(s));
    int id = atoi(s);
    
    Expense *e = NULL;
    for (int i = 0; i < expense_count; i++) {
        if (expenses[i].id == id) { e = &expenses[i]; break; }
    }
    
    if (!e) { printf("ID not found.\n"); return; }
    
    printf("Leave empty to keep current value.\n");
    
    char buf[128];
    
    printf("Date [%s]: ", e->date);
    get_input("", buf, sizeof(buf));
    if (strlen(buf) > 0) strcpy(e->date, buf);
    
    printf("Type [%s]: ", e->type);
    get_input("", buf, sizeof(buf));
    if (strlen(buf) > 0) strcpy(e->type, buf);

    printf("Amount [%.2f]: ", e->amount);
    get_input("", buf, sizeof(buf));
    if (strlen(buf) > 0) e->amount = atof(buf);
    
    printf("Category [%s]: ", e->category);
    get_input("", buf, sizeof(buf));
    if (strlen(buf) > 0) strcpy(e->category, buf);
    
    printf("Description [%s]: ", e->description);
    get_input("", buf, sizeof(buf));
    if (strlen(buf) > 0) strcpy(e->description, buf);
    
    save_expenses();
    printf("Entry updated.\n");
}

void prompt_summary() {
    char ym[16];
    time_t t = time(NULL);
    struct tm *lt = localtime(&t);
    char def[8];
    strftime(def, sizeof(def), "%Y-%m", lt);
    
    printf("Enter month (YYYY-MM) [%s]: ", def);
    get_input("", ym, sizeof(ym));
    if (strlen(ym) == 0) strcpy(ym, def);
    
    double total_inc = 0, total_exp = 0;
    
    printf("\nSummary for %s:\n", ym);
    
    // We can use a simple structural check for the date string
    // Date format YYYY-MM-DD. strncmp first 7 chars.
    
    for (int i = 0; i < expense_count; i++) {
        if (strncmp(expenses[i].date, ym, 7) == 0) {
            if (strcmp(expenses[i].type, "income") == 0) total_inc += expenses[i].amount;
            else total_exp += expenses[i].amount;
        }
    }
    
    printf("- Total Income:  %.2f\n", total_inc);
    printf("- Total Expense: %.2f\n", total_exp);
    printf("- Net Savings:   %.2f\n", total_inc - total_exp);
}

void prompt_budget_set() {
    Budget b;
    input_nonempty("Category: ", b.category, sizeof(b.category));
    b.limit = input_amount("Monthly Limit: ");
    add_budget_to_memory(b);
    save_budgets();
    printf("Budget set.\n");
}

void prompt_budget_view() {
    char ym[16];
    time_t t = time(NULL);
    struct tm *lt = localtime(&t);
    char def[8];
    strftime(def, sizeof(def), "%Y-%m", lt);
    
    printf("Enter month to check (YYYY-MM) [%s]: ", def);
    get_input("", ym, sizeof(ym));
    if (strlen(ym) == 0) strcpy(ym, def);

    printf("\n%-15s %10s %10s %10s\n", "Category", "Budget", "Spent", "Remaining");
    printf("--------------------------------------------------\n");
    
    bool found = false;
    for (int i = 0; i < budget_count; i++) {
        double spent = 0;
        // Calculate spent for this category in this month
        for (int j = 0; j < expense_count; j++) {
            if (strcmp(expenses[j].type, "expense") == 0 &&
                strcmp(expenses[j].category, budgets[i].category) == 0 &&
                strncmp(expenses[j].date, ym, 7) == 0) {
                spent += expenses[j].amount;
            }
        }
        printf("%-15s %10.2f %10.2f %10.2f\n", 
               budgets[i].category, budgets[i].limit, spent, budgets[i].limit - spent);
        found = true;
    }
    if (!found) printf("No budgets set.\n");
}

void export_csv() {
    char path[256];
    input_nonempty("Output filename (e.g. export.csv): ", path, sizeof(path));
    
    FILE *fp = fopen(path, "w");
    if (!fp) { printf("Error creating file.\n"); return; }
    
    fprintf(fp, "ID,Date,Type,Amount,Category,Description\n");
    for (int i = 0; i < expense_count; i++) {
        fprintf(fp, "%d,%s,%s,%.2f,%s,%s\n",
               expenses[i].id, expenses[i].date, expenses[i].type,
               expenses[i].amount, expenses[i].category, expenses[i].description);
    }
    fclose(fp);
    printf("Exported %d rows to %s.\n", expense_count, path);
}

// --- Main ---

int main() {
    load_expenses();
    load_budgets();
    
    while (true) {
        printf("\n=== Expense Tracker (File Based) ===\n");
        printf("1. Add Entry\n");
        printf("2. List Entries\n");
        printf("3. Edit Entry\n");
        printf("4. Delete Entry\n");
        printf("5. Monthly Summary\n");
        printf("6. Set Budget\n");
        printf("7. View Budgets\n");
        printf("8. Export CSV\n");
        printf("9. Quit\n");
        printf("Select: ");
        
        char choice[16];
        if (fgets(choice, sizeof(choice), stdin) == NULL) break;
        trim(choice);
        
        if (strcmp(choice, "1") == 0) prompt_add();
        else if (strcmp(choice, "2") == 0) prompt_list();
        else if (strcmp(choice, "3") == 0) prompt_edit();
        else if (strcmp(choice, "4") == 0) prompt_delete();
        else if (strcmp(choice, "5") == 0) prompt_summary();
        else if (strcmp(choice, "6") == 0) prompt_budget_set();
        else if (strcmp(choice, "7") == 0) prompt_budget_view();
        else if (strcmp(choice, "8") == 0) export_csv();
        else if (strcmp(choice, "9") == 0) break;
        else printf("Invalid option.\n");
    }
    
    // Cleanup
    if (expenses) free(expenses);
    if (budgets) free(budgets);
    printf("Goodbye!\n");
    
    return 0;
}
