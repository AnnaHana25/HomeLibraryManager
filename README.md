# Home Library Manager
 
A simple console program in C++ for managing a home library. It uses SQLite3, and all data is saved in the file `library.db`.
 
## Features
 
- Add, list, search and delete books
- Lend and return books
- See the books that are lent out
- See statistics: all books, lent books and books by genre
- Messages for wrong input
 
## Requirements
 
- Windows
- Microsoft C++ compiler (Visual Studio, Developer PowerShell)
- C++17
- SQLite amalgamation files `sqlite3.c` and `sqlite3.h` ([download](https://www.sqlite.org/download.html))
 
## Build and run
 
Put `sqlite3.c` and `sqlite3.h` in the same folder as `HomeLibraryManager.cpp`. Then run:
 
```powershell
cl /c /TC /O2 sqlite3.c
cl /EHsc /std:c++17 /I. HomeLibraryManager.cpp sqlite3.obj /Fe:library.exe
.\library.exe
```
 
## Menu
 
| Key | Action |
| --- | --- |
| 1 | Add a book |
| 2 | List books |
| 3 | Search by title or author |
| 4 | Delete a book |
| 5 | Lend a book |
| 6 | Return a book |
| 7 | Books lent out |
| 8 | Statistics |
| 0 | Exit |
 
## Database
 
| Table | Columns |
| --- | --- |
| `books` | id, title, author, year, genre |
| `loans` | id, book_id, borrower, loaned_at, returned_at |
 
## Rules
 
- Text fields cannot be empty.
- The year must be between 1 and the current year.
- A lent book cannot be lent again or deleted.
- Deleting a book also deletes its loan history.
 
## Notes
 
- Loan dates use UTC time.
- Non-Latin letters may not display or save correctly in the Windows console.
 
