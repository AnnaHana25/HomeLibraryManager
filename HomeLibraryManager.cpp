// Home Library Manager - a simple console program for managing a home library.
// Library used: SQLite3 (data is stored in the file library.db).
// Build: cl /c /TC /O2 sqlite3.c
// cl / EHsc / std:c++17 / I.HomeLibraryManager.cpp sqlite3.obj / Fe : library.exe
//.\library.exe

#include <iostream>
#include <string>
#include <sqlite3.h>
using namespace std;

sqlite3* db;        
bool echo = false;  

//  Input with validation 

// Reads a non-empty line
string readText(string prompt) {
    while (true) {
        cout << prompt;
        string s;
        if (!getline(cin, s)) exit(0);          
        if (echo) cout << s << "\n";
        if (!s.empty()) return s;
        cout << "  ! The field cannot be empty.\n";
    }
}

// Reads an integer between min and max
int readInt(string prompt, int min, int max) {
    while (true) {
        string s = readText(prompt);
        try {
            size_t pos;
            int n = stoi(s, &pos);
            if (pos != s.size()) throw 1;       
            if (n >= min && n <= max) return n;
            cout << "  ! The number must be between " << min << " and " << max << ".\n";
        }
        catch (...) {
            cout << "  ! Please enter a whole number.\n";
        }
    }
}

//  Working with SQLite 

// Executes SQL without parameters
void runSql(const char* sql) {
    char* err = nullptr;
    if (sqlite3_exec(db, sql, nullptr, nullptr, &err) != SQLITE_OK) {
        cout << "  ! Database error: " << err << "\n";
        sqlite3_free(err);
    }
}


int countWhere(const char* sql, int id = 0) {
    sqlite3_stmt* st;
    sqlite3_prepare_v2(db, sql, -1, &st, nullptr);   
    if (sqlite3_bind_parameter_count(st) > 0)
        sqlite3_bind_int(st, 1, id);                
    int result = 0;
    if (sqlite3_step(st) == SQLITE_ROW)              
        result = sqlite3_column_int(st, 0);          
    sqlite3_finalize(st);                            
    return result;
}

bool bookExists(int id) { return countWhere("SELECT COUNT(*) FROM books WHERE id = ?1", id) > 0; }
bool bookIsLent(int id) {
    return countWhere("SELECT COUNT(*) FROM loans WHERE book_id = ?1 AND returned_at IS NULL", id) > 0;
}

// Creates the tables if they do not exist yet
//Used AI
void createTables() {
    runSql("PRAGMA foreign_keys = ON;");  
    runSql(R"(
        CREATE TABLE IF NOT EXISTS books (
            id     INTEGER PRIMARY KEY AUTOINCREMENT,
            title  TEXT NOT NULL,
            author TEXT NOT NULL,
            year   INTEGER CHECK (year BETWEEN 1 AND 2100),
            genre  TEXT NOT NULL
        );
        CREATE TABLE IF NOT EXISTS loans (
            id          INTEGER PRIMARY KEY AUTOINCREMENT,
            book_id     INTEGER NOT NULL REFERENCES books(id) ON DELETE CASCADE,
            borrower    TEXT NOT NULL,
            loaned_at   TEXT NOT NULL DEFAULT (date('now')),
            returned_at TEXT
        );
    )");
}
// End used AI
//  Menu actions

void addBook() {
    string title = readText("Title: ");
    string author = readText("Author: ");
    int year = readInt("Year of publication: ", 1, 2100);
    string genre = readText("Genre: ");

    sqlite3_stmt* st;
    sqlite3_prepare_v2(db, "INSERT INTO books(title, author, year, genre) VALUES (?1, ?2, ?3, ?4)",
        -1, &st, nullptr);
    sqlite3_bind_text(st, 1, title.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(st, 2, author.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(st, 3, year);
    sqlite3_bind_text(st, 4, genre.c_str(), -1, SQLITE_TRANSIENT);
    if (sqlite3_step(st) == SQLITE_DONE)
        cout << "  OK: book added (ID = " << sqlite3_last_insert_rowid(db) << ").\n";
    else
        cout << "  ! Could not add the book: " << sqlite3_errmsg(db) << "\n";
    sqlite3_finalize(st);
}

// Prints the rows of a query: ID | Title | Author | Year | Genre | Status
void printBooks(sqlite3_stmt* st) {
    int n = 0;
    while (sqlite3_step(st) == SQLITE_ROW) {
        cout << sqlite3_column_int(st, 0) << " | " << sqlite3_column_text(st, 1) << " | "
            << sqlite3_column_text(st, 2) << " | " << sqlite3_column_int(st, 3) << " | "
            << sqlite3_column_text(st, 4) << " | " << sqlite3_column_text(st, 5) << "\n";
        n++;
    }
    if (n == 0) cout << "  (nothing found)\n";
}

// The status is calculated in SQL: an open loan means the book is "Lent out"
const char* BOOKS_SELECT =
"SELECT id, title, author, year, genre, "
"CASE WHEN EXISTS (SELECT 1 FROM loans WHERE book_id = books.id AND returned_at IS NULL) "
"THEN 'Lent out' ELSE 'Available' END FROM books ";

void listBooks() {
    cout << "ID | Title | Author | Year | Genre | Status\n";
    sqlite3_stmt* st;
    string sql = string(BOOKS_SELECT) + "ORDER BY title";
    sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr);
    printBooks(st);
    sqlite3_finalize(st);
}

void searchBooks() {
    string q = readText("Search text (in title or author): ");
    string pattern = "%" + q + "%";
    sqlite3_stmt* st;
    string sql = string(BOOKS_SELECT) + "WHERE title LIKE ?1 OR author LIKE ?1 ORDER BY title";
    sqlite3_prepare_v2(db, sql.c_str(), -1, &st, nullptr);
    sqlite3_bind_text(st, 1, pattern.c_str(), -1, SQLITE_TRANSIENT);
    printBooks(st);
    sqlite3_finalize(st);
}

void deleteBook() {
    int id = readInt("Book ID: ", 1, 1000000);
    if (!bookExists(id)) { cout << "  ! There is no book with this ID.\n"; return; }
    if (bookIsLent(id)) { cout << "  ! The book is lent out - return it first.\n"; return; }
    string answer = readText("Delete? (y/n): ");
    if (answer != "y") { cout << "  Cancelled.\n"; return; }

    sqlite3_stmt* st;
    sqlite3_prepare_v2(db, "DELETE FROM books WHERE id = ?1", -1, &st, nullptr);
    sqlite3_bind_int(st, 1, id);
    sqlite3_step(st);
    sqlite3_finalize(st);
    cout << "  OK: book deleted.\n";
}

void lendBook() {
    int id = readInt("Book ID: ", 1, 1000000);
    if (!bookExists(id)) { cout << "  ! There is no book with this ID.\n"; return; }
    if (bookIsLent(id)) { cout << "  ! This book is already lent out.\n"; return; }
    string who = readText("Lent to: ");

    sqlite3_stmt* st;
    sqlite3_prepare_v2(db, "INSERT INTO loans(book_id, borrower) VALUES (?1, ?2)", -1, &st, nullptr);
    sqlite3_bind_int(st, 1, id);
    sqlite3_bind_text(st, 2, who.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_step(st);
    sqlite3_finalize(st);
    cout << "  OK: book lent out.\n";
}

void returnBook() {
    int id = readInt("Book ID: ", 1, 1000000);
    if (!bookExists(id)) { cout << "  ! There is no book with this ID.\n"; return; }
    if (!bookIsLent(id)) { cout << "  ! This book was not lent out.\n"; return; }

    sqlite3_stmt* st;
    sqlite3_prepare_v2(db, "UPDATE loans SET returned_at = date('now') "
        "WHERE book_id = ?1 AND returned_at IS NULL", -1, &st, nullptr);
    sqlite3_bind_int(st, 1, id);
    sqlite3_step(st);
    sqlite3_finalize(st);
    cout << "  OK: book returned.\n";
}

void activeLoans() {
    sqlite3_stmt* st;
    sqlite3_prepare_v2(db,
        "SELECT books.id, books.title, loans.borrower, loans.loaned_at "
        "FROM loans JOIN books ON books.id = loans.book_id "
        "WHERE loans.returned_at IS NULL ORDER BY loans.loaned_at", -1, &st, nullptr);
    cout << "ID | Title | Borrower | Since\n";
    int n = 0;
    while (sqlite3_step(st) == SQLITE_ROW) {
        cout << sqlite3_column_int(st, 0) << " | " << sqlite3_column_text(st, 1) << " | "
            << sqlite3_column_text(st, 2) << " | " << sqlite3_column_text(st, 3) << "\n";
        n++;
    }
    if (n == 0) cout << "  (no books are lent out)\n";
    sqlite3_finalize(st);
}

void statistics() {
    cout << "Total books: " << countWhere("SELECT COUNT(*) FROM books") << "\n";
    cout << "Currently lent out: "
        << countWhere("SELECT COUNT(*) FROM loans WHERE returned_at IS NULL") << "\n";
    cout << "Books by genre:\n";
    sqlite3_stmt* st;
    sqlite3_prepare_v2(db, "SELECT genre, COUNT(*) FROM books GROUP BY genre ORDER BY COUNT(*) DESC",
        -1, &st, nullptr);
    while (sqlite3_step(st) == SQLITE_ROW)
        cout << "  " << sqlite3_column_text(st, 0) << ": " << sqlite3_column_int(st, 1) << "\n";
    sqlite3_finalize(st);
}

// Main program 

int main(int argc, char** argv) {
    if (argc > 1 && string(argv[1]) == "--echo") echo = true;

    if (sqlite3_open("library.db", &db) != SQLITE_OK) {
        cout << "Could not open the database.\n";
        return 1;
    }
    createTables();

    while (true) {
        cout << "\n===== HOME LIBRARY MANAGER =====\n"
            "1. Add a book\n2. List books\n3. Search\n4. Delete a book\n"
            "5. Lend a book\n6. Return a book\n7. Books lent out\n8. Statistics\n0. Exit\n";
        int choice = readInt("Your choice: ", 0, 8);
        if (choice == 1) addBook();
        else if (choice == 2) listBooks();
        else if (choice == 3) searchBooks();
        else if (choice == 4) deleteBook();
        else if (choice == 5) lendBook();
        else if (choice == 6) returnBook();
        else if (choice == 7) activeLoans();
        else if (choice == 8) statistics();
        else break;
    }
    sqlite3_close(db);
    cout << "Goodbye!\n";
    return 0;
}