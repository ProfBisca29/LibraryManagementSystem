// main.cpp
// The command line version of the library (the window version is LibraryWindow.cpp).
// It loads data/library_1M.csv as soon as it starts, and saves every change
// (add, edit, remove, borrow, return) back to that file.
//
// DATA STRUCTURES (all three hold the same books, so we can compare them):
//   catalog    std::unordered_map<int, Book>  HASH TABLE, key = book ID, holds the full books
//   idArray    std::vector<int>               UNSORTED ARRAY of book IDs (the file's order)
//   sortedIds  std::vector<int>               SORTED ARRAY of book IDs (smallest to largest)
//
// THE MENU AND ITS ALGORITHMS:
//   1. Search books       by ID: linear O(n), binary O(log n), hash table O(1)
//                         IDs starting with some digits: check every ID in the sorted array O(n)
//                         by title: linear search O(n)
//   2. Sort books         insertion O(n^2) (10 second limit), merge and quick O(n log n), radix O(d*n)
//   3. Borrow or return   hash table O(1), then saved to the file
//   4. Manage books       add, edit, remove (in all 3 structures, timed), then saved to the file
//   5. Library stats      O(n)
//   6. Scale-up test      every search and sort from 10k to 1M books, stamped with the date and time

#include <cctype>
#include <chrono>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

#include "Book.h"
#include "Dataset.h"
#include "Experiment.h"
#include "Search.h"
#include "Sort.h"
#include "Timer.h"

using namespace std;

// ---------- the data ----------

unordered_map<int, Book> catalog;  // HASH TABLE of every book, key = book ID
vector<int> idArray;               // UNSORTED ARRAY of book IDs
vector<int> sortedIds;             // SORTED ARRAY of book IDs

int nextBookId = 1;  // the ID the next added book gets

const string LIBRARY_FILE = string(DATA_DIR) + "/library_1M.csv";

// ---------- helpers ----------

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

// Prints a numbered list of choices and returns the number the user picks.
int pickOne(string question, vector<string> choices) {
    cout << question << endl;
    for (int i = 0; i < (int)choices.size(); i++) {
        cout << "  " << i + 1 << ". " << choices[i] << endl;
    }
    int choice = readNumber("Choose: ");
    cout << endl;
    return choice;
}

// Returns a lowercase copy of the text, so "Harry" and "harry" match.
string toLower(string text) {
    string lower = text;
    for (char& c : lower) {
        c = tolower((unsigned char)c);
    }
    return lower;
}

// Prints "found at position X" or "not found" after a search.
string foundText(int position) {
    string text = "not found";
    if (position != -1) {
        text = "found at position " + to_string(position);
    }
    return text;
}

// Saves every book back to library_1M.csv, so the change stays after the program closes.
void saveChanges() {
    auto start = chrono::steady_clock::now();
    saveCatalog(LIBRARY_FILE, idArray, catalog);
    cout << "Saved to data/library_1M.csv in " << formatTime(microsecondsSince(start)) << endl;
}

// ==================== 1. SEARCH BOOKS ====================

// One search can finish in less than a microsecond, which is too fast to time
// well, so we run each search this many times and show the average.
const int SEARCH_REPEATS = 100;

// Search by book ID three ways and compare the times.
void searchById() {
    int id = readNumber("Enter the book ID: ");

    // "volatile" makes the computer really redo the search every time instead
    // of being clever and reusing the first answer.
    volatile int target = id;
    int linearSpot = -1;
    int binarySpot = -1;
    bool inHashTable = false;

    // LINEAR SEARCH on the unsorted array: O(n)
    auto start = chrono::steady_clock::now();
    for (int i = 0; i < SEARCH_REPEATS; i++) {
        linearSpot = linearSearch(idArray, target);
    }
    double linearTime = microsecondsSince(start) / SEARCH_REPEATS;

    // BINARY SEARCH on the sorted array: O(log n)
    start = chrono::steady_clock::now();
    for (int i = 0; i < SEARCH_REPEATS; i++) {
        binarySpot = binarySearch(sortedIds, target);
    }
    double binaryTime = microsecondsSince(start) / SEARCH_REPEATS;

    // HASH TABLE lookup: O(1)
    start = chrono::steady_clock::now();
    for (int i = 0; i < SEARCH_REPEATS; i++) {
        int key = target;
        inHashTable = catalog.count(key) > 0;
    }
    double hashTime = microsecondsSince(start) / SEARCH_REPEATS;

    if (inHashTable) {
        cout << catalog[id].toString() << endl;
    } else {
        cout << "No book with that ID." << endl;
    }
    cout << endl << "Average time per search (" << SEARCH_REPEATS << " runs each):" << endl;
    cout << "Linear search  (unsorted array, O(n)):     " << formatTime(linearTime)
         << ", " << foundText(linearSpot) << endl;
    cout << "Binary search  (sorted array, O(log n)):   " << formatTime(binaryTime)
         << ", " << foundText(binarySpot) << endl;
    cout << "Hash table     (unordered_map, O(1)):      " << formatTime(hashTime)
         << ", " << (inHashTable ? "found" : "not found") << endl;
}

// Find every book whose ID starts with some digits, like 87.
void searchByPrefix() {
    string digits = readText("Enter the first digits of the ID (like 87): ");
    if (digits == "") {
        return;
    }
    auto start = chrono::steady_clock::now();
    vector<int> matches = findIdsStartingWith(sortedIds, digits);
    double timeTaken = microsecondsSince(start);

    cout << "Found " << matches.size() << " books whose ID starts with " << digits << ". First 10:" << endl;
    for (int i = 0; i < 10 && i < (int)matches.size(); i++) {
        cout << "  " << catalog[matches[i]].toString() << endl;
    }
    cout << "(checked every ID in the sorted array: " << formatTime(timeTaken) << ")" << endl;
}

// Search by title with a linear search, O(n).
// The hash table is keyed by ID, not title, so we have to check every book.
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

    cout << "Found " << totalMatches << " books. First 10:" << endl;
    for (Book& book : matches) {
        cout << "  " << book.toString() << endl;
    }
    cout << "(linear search through " << catalog.size() << " books took "
         << formatTime(timeTaken) << ")" << endl;
}

void searchBooks() {
    int choice = pickOne("Search by what?", {"Book ID (3 ways: linear, binary, hash table)",
                                             "IDs that start with some digits", "Title"});
    if (choice == 1) {
        searchById();
    } else if (choice == 2) {
        searchByPrefix();
    } else if (choice == 3) {
        searchByTitle();
    } else {
        cout << "Please pick 1, 2 or 3." << endl;
    }
}

// ==================== 2. SORT BOOKS ====================

// Insertion sort gets this many seconds before it gives up.
const double INSERTION_SECONDS = 10;

void sortBooks() {
    int what = pickOne("What do you want to sort?",
                       {"Book ID, smallest to largest", "Book ID, largest to smallest"});
    if (what != 1 && what != 2) {
        cout << "Please pick 1 or 2." << endl;
        return;
    }

    int total = (int)idArray.size();
    int n = readNumber("How many books? (press Enter for all " + to_string(total) + "): ");
    if (n <= 0 || n > total) {
        n = total;
    }

    // The first n IDs from the unsorted array. Each sort gets its own copy of these.
    vector<int> unsorted(idArray.begin(), idArray.begin() + n);
    cout << endl << "Sorting " << n << " books (insertion sort gets up to 10 seconds)..." << endl;

    // MERGE SORT: O(n log n)
    vector<int> mergeResult = unsorted;
    auto start = chrono::steady_clock::now();
    mergeSort(mergeResult);
    cout << "Merge sort      (O(n log n)):  " << formatTime(microsecondsSince(start)) << endl;

    // QUICK SORT: O(n log n) on average
    vector<int> quickResult = unsorted;
    start = chrono::steady_clock::now();
    quickSort(quickResult);
    cout << "Quick sort      (O(n log n)):  " << formatTime(microsecondsSince(start)) << endl;

    // RADIX SORT: O(d * n)
    vector<int> radixResult = unsorted;
    start = chrono::steady_clock::now();
    radixSort(radixResult);
    cout << "Radix sort      (O(d * n)):    " << formatTime(microsecondsSince(start)) << endl;

    // INSERTION SORT: O(n^2), stops after 10 seconds
    vector<int> insertionResult = unsorted;
    start = chrono::steady_clock::now();
    int sortedCount = insertionSort(insertionResult, INSERTION_SECONDS);
    double insertionTime = microsecondsSince(start);
    if (sortedCount == n) {
        cout << "Insertion sort  (O(n^2)):      " << formatTime(insertionTime) << endl;
    } else {
        cout << "Insertion sort  (O(n^2)):      didn't finish in 10 seconds, it only got through "
             << sortedCount << " of " << n << " books" << endl;
    }

    if (isSorted(mergeResult) && isSorted(quickResult) && isSorted(radixResult)) {
        cout << "Checked: the books are in the right order." << endl;
    } else {
        cout << "WARNING: a sort result is out of order!" << endl;
    }

    // Largest to smallest: flip the sorted array
    if (what == 2) {
        reverseOrder(mergeResult);
    }

    cout << endl << "First 5 books after sorting:" << endl;
    for (int i = 0; i < 5 && i < n; i++) {
        cout << "  " << catalog[mergeResult[i]].toString() << endl;
    }
}

// ==================== 3. BORROW OR RETURN ====================

void borrowOrReturn() {
    int id = readNumber("Enter the book ID: ");
    if (catalog.count(id) == 0) {  // HASH TABLE SEARCH: O(1)
        cout << "No book with that ID." << endl;
        return;
    }
    Book& book = catalog[id];
    cout << book.toString() << endl;

    if (book.borrowedBy == "") {
        string answer = readText("It's available. Borrow it? (y/n): ");
        if (answer == "y" || answer == "Y") {
            book.borrowedBy = "yes";
            cout << "Borrowed: " << book.title << endl;
            saveChanges();
        }
    } else {
        string answer = readText("It's borrowed. Return it? (y/n): ");
        if (answer == "y" || answer == "Y") {
            book.borrowedBy = "";
            cout << "Returned: " << book.title << endl;
            saveChanges();
        }
    }
}

// ==================== 4. MANAGE BOOKS ====================

// Add a book to all three structures and time each one.
void addBook() {
    Book book;
    book.title = readText("Title: ");
    if (book.title == "") {
        cout << "A book needs a title." << endl;
        return;
    }
    book.author = readText("Author: ");
    book.year = readNumber("Year: ");
    if (book.year < 0) {
        book.year = 0;
    }
    book.bookId = nextBookId;
    nextBookId++;

    // HASH TABLE INSERT: O(1)
    auto start = chrono::steady_clock::now();
    catalog[book.bookId] = book;
    double hashTime = microsecondsSince(start);

    // UNSORTED ARRAY INSERT: add to the end, O(1)
    start = chrono::steady_clock::now();
    idArray.push_back(book.bookId);
    double unsortedTime = microsecondsSince(start);

    // SORTED ARRAY INSERT: O(n) in general, because everything after the spot shifts.
    // A new book gets the biggest ID so far, so here it lands at the very end.
    start = chrono::steady_clock::now();
    insertSorted(sortedIds, book.bookId);
    double sortedTime = microsecondsSince(start);

    cout << "Added: " << book.toString() << endl << endl;
    cout << "Hash table insert       (O(1)):  " << formatTime(hashTime) << endl;
    cout << "Unsorted array insert   (O(1)):  " << formatTime(unsortedTime) << endl;
    cout << "Sorted array insert     (O(n)):  " << formatTime(sortedTime) << endl;
    saveChanges();
}

// Change a book's title, author or year. Finding it is a hash table lookup, O(1).
void editBook() {
    int id = readNumber("Enter the book ID to edit: ");
    if (catalog.count(id) == 0) {
        cout << "No book with that ID." << endl;
        return;
    }
    Book& book = catalog[id];
    cout << "Now: " << book.toString() << endl;
    cout << "Press Enter to keep the old value." << endl;

    string title = readText("New title: ");
    if (title != "") {
        book.title = title;
    }
    string author = readText("New author: ");
    if (author != "") {
        book.author = author;
    }
    string yearText = readText("New year: ");
    if (yearText != "") {
        try {
            book.year = stoi(yearText);
        } catch (...) {
            cout << "That year isn't a number, so it wasn't changed." << endl;
        }
    }
    cout << "Updated: " << book.toString() << endl;
    saveChanges();
}

// Remove a book from all three structures and time each one.
void removeBook() {
    int id = readNumber("Enter the book ID to remove: ");
    if (catalog.count(id) == 0) {
        cout << "No book with that ID." << endl;
        return;
    }
    if (catalog[id].borrowedBy != "") {
        cout << "That book is borrowed. Return it first." << endl;
        return;
    }
    string title = catalog[id].title;

    // HASH TABLE DELETE: O(1)
    auto start = chrono::steady_clock::now();
    catalog.erase(id);
    double hashTime = microsecondsSince(start);

    // UNSORTED ARRAY DELETE: linear search to find it, then shift everything after it, O(n)
    start = chrono::steady_clock::now();
    removeUnsorted(idArray, id);
    double unsortedTime = microsecondsSince(start);

    // SORTED ARRAY DELETE: binary search to find it, then shift everything after it, O(n)
    start = chrono::steady_clock::now();
    removeSorted(sortedIds, id);
    double sortedTime = microsecondsSince(start);

    cout << "Removed #" << id << ": " << title << endl << endl;
    cout << "Hash table delete       (O(1)):  " << formatTime(hashTime) << endl;
    cout << "Unsorted array delete   (O(n)):  " << formatTime(unsortedTime) << endl;
    cout << "Sorted array delete     (O(n)):  " << formatTime(sortedTime) << endl;
    saveChanges();
}

void manageBooks() {
    int choice = pickOne("What do you want to do?", {"Add a book", "Edit a book", "Remove a book"});
    if (choice == 1) {
        addBook();
    } else if (choice == 2) {
        editBook();
    } else if (choice == 3) {
        removeBook();
    } else {
        cout << "Please pick 1, 2 or 3." << endl;
    }
}

// ==================== 5. LIBRARY STATS ====================

void showStats() {
    int borrowed = 0;
    for (auto& entry : catalog) {
        if (entry.second.borrowedBy != "") {
            borrowed++;
        }
    }
    cout << "Total books:     " << catalog.size() << endl;
    cout << "Borrowed:        " << borrowed << endl;
    cout << "Available:       " << catalog.size() - borrowed << endl;
    cout << "Unsorted array:  " << idArray.size() << " IDs" << endl;
    cout << "Sorted array:    " << sortedIds.size() << " IDs" << endl;
}

// ==================== 6. SCALE-UP TIMING TEST ====================

void scaleTest() {
    cout << "This runs every search and sort at 10,000, 50,000, 100,000, 500,000" << endl;
    cout << "and 1,000,000 books, stamped with today's date and time." << endl;
    cout << "It takes less than a minute (longer in a Debug build)." << endl;
    string answer = readText("Start? (y/n): ");
    if (answer != "y" && answer != "Y") {
        return;
    }
    runScaleTest(idArray, string(DATA_DIR) + "/results.csv", string(DATA_DIR) + "/results_history.csv");
}

// ==================== start of the program ====================

// Reads library_1M.csv and puts every book into the hash table and the unsorted array.
void loadCatalog() {
    vector<Book> books = loadLibrary(LIBRARY_FILE);
    for (Book& book : books) {
        catalog[book.bookId] = book;      // HASH TABLE INSERT: O(1) each, O(n) for all
        idArray.push_back(book.bookId);   // UNSORTED ARRAY INSERT: O(1) each, O(n) for all
        if (book.bookId >= nextBookId) {
            nextBookId = book.bookId + 1;
        }
    }
}

int main() {
    cout << "Loading the library..." << endl;
    auto start = chrono::steady_clock::now();
    loadCatalog();
    double loadTime = microsecondsSince(start);

    if (catalog.size() == 0) {
        cout << "Couldn't read data/library_1M.csv. Run generate_dataset first." << endl;
        return 1;
    }
    backupOnce(LIBRARY_FILE, string(DATA_DIR) + "/library_1M_backup.csv");
    cout << "Loaded " << catalog.size() << " books into the hash table and the unsorted array in "
         << formatTime(loadTime) << endl;

    // Make the sorted array: copy the unsorted one and sort it with our merge sort.
    start = chrono::steady_clock::now();
    sortedIds = idArray;
    mergeSort(sortedIds);
    cout << "Built the sorted array with merge sort in " << formatTime(microsecondsSince(start)) << endl;

    while (true) {
        cout << endl;
        cout << "===== Library Menu =====" << endl;
        cout << "1. Search books" << endl;
        cout << "2. Sort books" << endl;
        cout << "3. Borrow or return a book" << endl;
        cout << "4. Manage books (add, edit, remove)" << endl;
        cout << "5. Library stats" << endl;
        cout << "6. Scale-up timing test" << endl;
        cout << "0. Exit" << endl;

        int choice = readNumber("Choose an option: ");
        if (!cin) {
            break;  // no more input
        }
        cout << endl;

        switch (choice) {
            case 1: searchBooks(); break;
            case 2: sortBooks(); break;
            case 3: borrowOrReturn(); break;
            case 4: manageBooks(); break;
            case 5: showStats(); break;
            case 6: scaleTest(); break;
            case 0: cout << "Goodbye!" << endl; return 0;
            default: cout << "Please pick a number from the menu." << endl;
        }
    }
    return 0;
}
