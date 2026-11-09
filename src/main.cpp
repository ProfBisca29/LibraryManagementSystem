// main.cpp
// Our first UI: a command line menu for the library.
//
// DATA STRUCTURE: std::unordered_map<int, Book>  (a HASH TABLE)
//   key   = copy ID
//   value = the Book
//   A hash table jumps straight to a key instead of checking every book,
//   so search, insert and delete by ID are all O(1) on average.
//
// ALGORITHMS SHOWN IN THE MENU:
//   Search by ID     -> hash table lookup, O(1)
//   Search by title  -> linear search through every book, O(n)
//                       (the hash table is keyed by ID, not title)
//   Add / Remove     -> hash table insert / delete, O(1)
//
// TIMING: every action uses std::chrono to print how long it took, so you
// can see O(1) vs O(n) on a million books.
//
// Changes only stay in memory while the program runs. They aren't saved to the file.

#include <cctype>
#include <chrono>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

#include "Book.h"
#include "Dataset.h"

using namespace std;

// THE HASH TABLE that holds the whole library
unordered_map<int, Book> catalog;

// The ID the next added book will get
int nextCopyId = 1;

// ---------- helpers ----------

// TIMING: returns how many microseconds have passed since start.
double microsecondsSince(chrono::steady_clock::time_point start) {
    auto end = chrono::steady_clock::now();
    double timeTaken = chrono::duration<double, micro>(end - start).count();
    return timeTaken;
}

// Prints a question and returns the line the user types.
string readText(string prompt) {
    cout << prompt;
    string text;
    getline(cin, text);
    return text;
}

// Prints a question and returns the number the user types, or -1 if it isn't a number.
int readNumber(string prompt) {
    string text = readText(prompt);
    int number = -1;
    try {
        number = stoi(text);
    } catch (...) {
        number = -1;
    }
    return number;
}

// Returns a lowercase copy of the text, so "Harry" and "harry" match.
string toLower(string text) {
    string lower = text;
    for (char& c : lower) {
        c = tolower((unsigned char)c);
    }
    return lower;
}

// ---------- menu options ----------

// 1. SEARCH BY ID: hash table lookup, O(1)
void searchById() {
    int id = readNumber("Enter the copy ID: ");

    auto start = chrono::steady_clock::now();
    bool found = catalog.count(id) > 0;  // HASH TABLE SEARCH: O(1)
    double timeTaken = microsecondsSince(start);

    if (found) {
        cout << catalog[id].toString() << endl;
    } else {
        cout << "No book with that ID." << endl;
    }
    cout << "(hash table search took " << timeTaken << " microseconds)" << endl;
}

// 2. SEARCH BY TITLE: linear search, O(n)
// The hash table is keyed by ID, so to search by title we have to check every book.
void searchByTitle() {
    string text = toLower(readText("Enter part of the title: "));
    if (text == "") {
        return;
    }

    vector<Book> matches;
    int totalMatches = 0;

    auto start = chrono::steady_clock::now();
    for (auto& entry : catalog) {  // LINEAR SEARCH: check every book one by one, O(n)
        Book& book = entry.second;
        if (toLower(book.title).find(text) != string::npos) {
            totalMatches++;
            if (matches.size() < 10) {
                matches.push_back(book);  // keep the first 10 to print
            }
        }
    }
    double timeTaken = microsecondsSince(start);

    cout << "Found " << totalMatches << " copies. First 10:" << endl;
    for (Book& book : matches) {
        cout << "  " << book.toString() << endl;
    }
    cout << "(linear search through " << catalog.size() << " books took "
         << timeTaken / 1000 << " ms)" << endl;
}

// 3. BORROW: find the copy in the hash table (O(1)) and save who has it
void borrowBook() {
    int id = readNumber("Enter the copy ID: ");
    if (catalog.count(id) == 0) {
        cout << "No book with that ID." << endl;
        return;
    }

    Book& book = catalog[id];
    if (book.borrowedBy != "") {
        cout << "Sorry, " << book.borrowedBy << " already has that copy." << endl;
        return;
    }

    string name = readText("Who is borrowing it? ");
    if (name == "") {
        cout << "A name is needed to borrow a book." << endl;
        return;
    }
    book.borrowedBy = name;
    cout << name << " borrowed: " << book.title << endl;
}

// 4. RETURN: find the copy in the hash table (O(1)) and clear who had it
void returnBook() {
    int id = readNumber("Enter the copy ID: ");
    if (catalog.count(id) == 0) {
        cout << "No book with that ID." << endl;
        return;
    }

    Book& book = catalog[id];
    if (book.borrowedBy == "") {
        cout << "That copy isn't checked out." << endl;
        return;
    }
    cout << book.borrowedBy << " returned: " << book.title << endl;
    book.borrowedBy = "";
}

// 5. ADD: insert a new copy into the hash table, O(1)
void addBook() {
    Book book;
    book.title = readText("Title: ");
    book.author = readText("Author: ");
    book.year = readNumber("Year: ");
    if (book.year < 0) {
        book.year = 0;
    }
    book.copyId = nextCopyId;
    nextCopyId++;

    auto start = chrono::steady_clock::now();
    catalog[book.copyId] = book;  // HASH TABLE INSERT: O(1)
    double timeTaken = microsecondsSince(start);

    cout << "Added: " << book.toString() << endl;
    cout << "(hash table insert took " << timeTaken << " microseconds)" << endl;
}

// 6. REMOVE: delete a copy from the hash table, O(1)
void removeBook() {
    int id = readNumber("Enter the copy ID to remove: ");

    auto start = chrono::steady_clock::now();
    bool removed = catalog.erase(id) > 0;  // HASH TABLE DELETE: O(1)
    double timeTaken = microsecondsSince(start);

    if (removed) {
        cout << "Removed copy #" << id << endl;
    } else {
        cout << "No book with that ID." << endl;
    }
    cout << "(hash table delete took " << timeTaken << " microseconds)" << endl;
}

// 7. Print the first 10 books in the hash table
void showSomeBooks() {
    int shown = 0;
    for (auto& entry : catalog) {
        cout << "  " << entry.second.toString() << endl;
        shown++;
        if (shown == 10) {
            break;
        }
    }
}

// 8. Count how many copies there are and how many are checked out
void showStats() {
    int borrowed = 0;
    for (auto& entry : catalog) {
        if (entry.second.borrowedBy != "") {
            borrowed++;
        }
    }
    cout << "Total copies: " << catalog.size() << endl;
    cout << "Checked out:  " << borrowed << endl;
    cout << "Available:    " << catalog.size() - borrowed << endl;
}

// ---------- start of the program ----------

// Reads library_1M.csv and puts every book into the hash table.
// The vector is only needed while loading, and it gets freed when this function ends.
void loadCatalog() {
    vector<Book> books = loadLibrary(string(DATA_DIR) + "/library_1M.csv");
    for (Book& book : books) {
        catalog[book.copyId] = book;  // HASH TABLE INSERT: O(1) each, O(n) for all of them
        if (book.copyId >= nextCopyId) {
            nextCopyId = book.copyId + 1;
        }
    }
}

int main() {
    cout << "Loading the library..." << endl;
    auto start = chrono::steady_clock::now();
    loadCatalog();
    double seconds = microsecondsSince(start) / 1000000;

    if (catalog.size() == 0) {
        cout << "Couldn't find data/library_1M.csv. Run generate_dataset first." << endl;
        return 1;
    }
    cout << "Loaded " << catalog.size() << " books into the hash table in "
         << seconds << " seconds" << endl;

    while (true) {
        cout << endl;
        cout << "===== Library Menu =====" << endl;
        cout << "1. Search by copy ID" << endl;
        cout << "2. Search by title" << endl;
        cout << "3. Borrow a book" << endl;
        cout << "4. Return a book" << endl;
        cout << "5. Add a book" << endl;
        cout << "6. Remove a book" << endl;
        cout << "7. Show some books" << endl;
        cout << "8. Library stats" << endl;
        cout << "0. Exit" << endl;

        int choice = readNumber("Choose an option: ");
        if (!cin) {
            break;  // no more input
        }
        cout << endl;

        switch (choice) {
            case 1: searchById(); break;
            case 2: searchByTitle(); break;
            case 3: borrowBook(); break;
            case 4: returnBook(); break;
            case 5: addBook(); break;
            case 6: removeBook(); break;
            case 7: showSomeBooks(); break;
            case 8: showStats(); break;
            case 0: cout << "Goodbye!" << endl; return 0;
            default: cout << "Please pick a number from the menu." << endl;
        }
    }
    return 0;
}
