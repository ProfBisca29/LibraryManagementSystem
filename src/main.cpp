// main.cpp
// The library program: a command line menu.
// It loads data/library_1M.csv (made once by generate_dataset) as soon as it starts.
//
// DATA STRUCTURES (all three hold the same books, so we can compare them):
//   catalog    std::unordered_map<int, Book>  HASH TABLE, key = book ID, holds the full books
//   idArray    std::vector<int>               UNSORTED ARRAY of book IDs (in the shuffled file order)
//   sortedIds  std::vector<int>               SORTED ARRAY of book IDs (smallest to largest)
//   users      std::unordered_map<int, User>  HASH TABLE of library members, key = user ID
//
// The arrays only hold IDs, not whole books. When we find an ID in an array,
// we get the full book from the hash table.
//
// ALGORITHMS IN THE MENU:
//   1. Search by ID     linear search O(n), binary search O(log n), hash table O(1)
//   2. Search by title  linear search O(n)
//   5. Add a book       hash table O(1), unsorted array O(1), sorted array O(n)
//   6. Remove a book    hash table O(1), unsorted array O(n), sorted array O(n)
//   7. Sort books       insertion sort O(n^2), merge sort O(n log n), quick sort O(n log n)
//   9. Scale-up test    runs everything at 10k, 50k, 100k, 500k and 1M books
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
#include "Experiment.h"
#include "Search.h"
#include "Sort.h"
#include "Timer.h"
#include "User.h"

using namespace std;

// ---------- the data ----------

unordered_map<int, Book> catalog;  // HASH TABLE of every book, key = book ID
vector<int> idArray;               // UNSORTED ARRAY of book IDs
vector<int> sortedIds;             // SORTED ARRAY of book IDs
unordered_map<int, User> users;    // HASH TABLE of users, key = user ID

int nextBookId = 1;  // the ID the next added book gets
int nextUserId = 1;  // the ID the next added user gets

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

// Returns a lowercase copy of the text, so "Harry" and "harry" match.
string toLower(string text) {
    string lower = text;
    for (char& c : lower) {
        c = tolower((unsigned char)c);
    }
    return lower;
}

// Returns the name of whoever has this book, like "Sergio Alegre".
string borrowerName(const Book& book) {
    string name = "user #" + book.borrowedBy;
    try {
        int userId = stoi(book.borrowedBy);
        if (users.count(userId) > 0) {
            name = users[userId].name;
        }
    } catch (...) {
        // not a number, keep "user #..."
    }
    return name;
}

// Prints "found at position X" or "not found" after a search.
string foundText(int position) {
    string text = "not found";
    if (position != -1) {
        text = "found at position " + to_string(position);
    }
    return text;
}

// ---------- 1. SEARCH BY BOOK ID, THREE WAYS ----------

// One search can finish in less than a microsecond, which is too fast to time
// well, so we run each search this many times and show the average.
const int SEARCH_REPEATS = 100;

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

// ---------- 2. SEARCH BY TITLE: linear search, O(n) ----------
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

// ---------- 3. BORROW A BOOK ----------

void borrowBook() {
    int id = readNumber("Enter the book ID: ");
    if (catalog.count(id) == 0) {  // HASH TABLE SEARCH: O(1)
        cout << "No book with that ID." << endl;
        return;
    }
    Book& book = catalog[id];
    if (book.borrowedBy != "") {
        cout << "Sorry, " << borrowerName(book) << " already has that book." << endl;
        return;
    }

    int userId = readNumber("Enter the user ID of who is borrowing it: ");
    if (users.count(userId) == 0) {  // HASH TABLE SEARCH: O(1)
        cout << "No user with that ID. Add or list users with option 11." << endl;
        return;
    }
    book.borrowedBy = to_string(userId);
    users[userId].booksOut++;
    cout << users[userId].name << " borrowed: " << book.title << endl;
}

// ---------- 4. RETURN A BOOK ----------

void returnBook() {
    int id = readNumber("Enter the book ID: ");
    if (catalog.count(id) == 0) {
        cout << "No book with that ID." << endl;
        return;
    }
    Book& book = catalog[id];
    if (book.borrowedBy == "") {
        cout << "That book isn't checked out." << endl;
        return;
    }

    cout << borrowerName(book) << " returned: " << book.title << endl;
    try {
        int userId = stoi(book.borrowedBy);
        if (users.count(userId) > 0) {
            users[userId].booksOut--;
        }
    } catch (...) {
        // borrowedBy wasn't a user ID, nothing to update
    }
    book.borrowedBy = "";
}

// ---------- 5. ADD A BOOK to all three structures ----------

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
}

// ---------- 6. REMOVE A BOOK from all three structures ----------

void removeBook() {
    int id = readNumber("Enter the book ID to remove: ");
    if (catalog.count(id) == 0) {
        cout << "No book with that ID." << endl;
        return;
    }
    if (catalog[id].borrowedBy != "") {
        cout << borrowerName(catalog[id]) << " has that book. Return it first." << endl;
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
}

// ---------- 7. SORT BOOKS, THREE WAYS ----------

void sortBooks() {
    cout << "What do you want to sort?" << endl;
    cout << "1. Book ID, smallest to largest" << endl;
    cout << "2. Book ID, largest to smallest" << endl;
    int what = readNumber("Choose: ");
    if (what != 1 && what != 2) {
        cout << "Please pick 1 or 2." << endl;
        return;
    }
    bool ascending = (what == 1);

    int total = (int)idArray.size();
    int n = readNumber("How many books? (press Enter for all " + to_string(total) + "): ");
    if (n <= 0 || n > total) {
        n = total;
    }

    // The first n IDs from the unsorted array. Each sort gets its own copy of these.
    vector<int> unsorted(idArray.begin(), idArray.begin() + n);
    cout << endl << "Sorting " << n << " books..." << endl;

    // MERGE SORT: O(n log n)
    vector<int> mergeResult = unsorted;
    auto start = chrono::steady_clock::now();
    mergeSort(mergeResult, ascending);
    double mergeTime = microsecondsSince(start);
    cout << "Merge sort      (O(n log n)):  " << formatTime(mergeTime) << endl;

    // QUICK SORT: O(n log n) on average
    vector<int> quickResult = unsorted;
    start = chrono::steady_clock::now();
    quickSort(quickResult, ascending);
    double quickTime = microsecondsSince(start);
    cout << "Quick sort      (O(n log n)):  " << formatTime(quickTime) << endl;

    // INSERTION SORT: O(n^2), only on smaller sizes
    if (n <= INSERTION_LIMIT) {
        vector<int> insertionResult = unsorted;
        start = chrono::steady_clock::now();
        insertionSort(insertionResult, ascending);
        double insertionTime = microsecondsSince(start);
        cout << "Insertion sort  (O(n^2)):      " << formatTime(insertionTime) << endl;
    } else {
        cout << "Insertion sort  (O(n^2)):      skipped, it would take too long on "
             << n << " books. Try " << INSERTION_LIMIT << " or fewer." << endl;
    }

    if (isSorted(mergeResult, ascending) && isSorted(quickResult, ascending)) {
        cout << "Checked: the books are in the right order." << endl;
    } else {
        cout << "WARNING: a sort result is out of order!" << endl;
    }

    cout << endl << "First 5 books after sorting:" << endl;
    for (int i = 0; i < 5 && i < n; i++) {
        cout << "  " << catalog[mergeResult[i]].toString() << endl;
    }
}

// ---------- 8. LIBRARY STATS ----------

void showStats() {
    int borrowed = 0;
    for (auto& entry : catalog) {
        if (entry.second.borrowedBy != "") {
            borrowed++;
        }
    }
    cout << "Total books:     " << catalog.size() << endl;
    cout << "Checked out:     " << borrowed << endl;
    cout << "Available:       " << catalog.size() - borrowed << endl;
    cout << "Users:           " << users.size() << endl;
    cout << "Unsorted array:  " << idArray.size() << " IDs" << endl;
    cout << "Sorted array:    " << sortedIds.size() << " IDs" << endl;
}

// ---------- 9. SCALE-UP TIMING TEST ----------

void scaleTest() {
    cout << "This runs every search and sort at 10,000, 50,000, 100,000, 500,000" << endl;
    cout << "and 1,000,000 books and saves the times to data/results.csv." << endl;
    cout << "It can take a few minutes, longer in a Debug build." << endl;
    string answer = readText("Start? (y/n): ");
    if (answer != "y" && answer != "Y") {
        return;
    }
    runScaleTest(idArray, string(DATA_DIR) + "/results.csv");
}

// ---------- 10. EDIT A BOOK ----------

void editBook() {
    int id = readNumber("Enter the book ID to edit: ");
    if (catalog.count(id) == 0) {  // HASH TABLE SEARCH: O(1)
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
}

// ---------- 11. MANAGE USERS ----------

void addUser() {
    User user;
    user.name = readText("Name: ");
    if (user.name == "") {
        cout << "A user needs a name." << endl;
        return;
    }
    user.email = readText("Email (optional): ");
    user.userId = nextUserId;
    nextUserId++;
    users[user.userId] = user;  // HASH TABLE INSERT: O(1)
    cout << "Added: " << user.toString() << endl;
}

void editUser() {
    int id = readNumber("Enter the user ID to edit: ");
    if (users.count(id) == 0) {
        cout << "No user with that ID." << endl;
        return;
    }
    User& user = users[id];
    cout << "Now: " << user.toString() << endl;
    cout << "Press Enter to keep the old value." << endl;

    string name = readText("New name: ");
    if (name != "") {
        user.name = name;
    }
    string email = readText("New email: ");
    if (email != "") {
        user.email = email;
    }
    cout << "Updated: " << user.toString() << endl;
}

void removeUser() {
    int id = readNumber("Enter the user ID to remove: ");
    if (users.count(id) == 0) {
        cout << "No user with that ID." << endl;
        return;
    }
    if (users[id].booksOut > 0) {
        cout << users[id].name << " still has " << users[id].booksOut
             << " book(s) out. They need to return them first." << endl;
        return;
    }
    cout << "Removed: " << users[id].name << endl;
    users.erase(id);  // HASH TABLE DELETE: O(1)
}

void listUsers() {
    if (users.size() == 0) {
        cout << "No users yet." << endl;
        return;
    }
    // Going through the IDs in order prints the users in order.
    for (int id = 1; id < nextUserId; id++) {
        if (users.count(id) > 0) {
            cout << "  " << users[id].toString() << endl;
        }
    }
}

void manageUsers() {
    while (true) {
        cout << endl;
        cout << "----- Users -----" << endl;
        cout << "1. Add a user" << endl;
        cout << "2. Edit a user" << endl;
        cout << "3. Remove a user" << endl;
        cout << "4. List users" << endl;
        cout << "0. Back to the main menu" << endl;

        int choice = readNumber("Choose an option: ");
        if (!cin) {
            return;  // no more input
        }
        cout << endl;

        switch (choice) {
            case 1: addUser(); break;
            case 2: editUser(); break;
            case 3: removeUser(); break;
            case 4: listUsers(); break;
            case 0: return;
            default: cout << "Please pick a number from the menu." << endl;
        }
    }
}

// ---------- start of the program ----------

// Reads library_1M.csv and puts every book into the hash table and the unsorted array.
// The vector of books is only needed while loading, and it's freed when this function ends.
void loadCatalog() {
    vector<Book> books = loadLibrary(string(DATA_DIR) + "/library_1M.csv");
    for (Book& book : books) {
        catalog[book.bookId] = book;      // HASH TABLE INSERT: O(1) each, O(n) for all
        idArray.push_back(book.bookId);   // UNSORTED ARRAY INSERT: O(1) each, O(n) for all
        if (book.bookId >= nextBookId) {
            nextBookId = book.bookId + 1;
        }
    }
}

// A few starting users, so you can borrow books right away.
void addStartingUsers() {
    vector<string> names = {"Sarem Mahmood", "Sergio Alegre", "Andrew"};
    for (string name : names) {
        User user;
        user.userId = nextUserId;
        user.name = name;
        users[user.userId] = user;
        nextUserId++;
    }
}

int main() {
    cout << "Loading the library..." << endl;
    auto start = chrono::steady_clock::now();
    loadCatalog();
    double loadTime = microsecondsSince(start);

    if (catalog.size() == 0) {
        cout << "Couldn't find data/library_1M.csv. Run generate_dataset first." << endl;
        return 1;
    }
    cout << "Loaded " << catalog.size() << " books into the hash table and the unsorted array in "
         << formatTime(loadTime) << endl;

    // Make the sorted array: copy the unsorted one and sort it with our merge sort.
    start = chrono::steady_clock::now();
    sortedIds = idArray;
    mergeSort(sortedIds, true);
    double sortTime = microsecondsSince(start);
    cout << "Built the sorted array with merge sort in " << formatTime(sortTime) << endl;

    addStartingUsers();

    while (true) {
        cout << endl;
        cout << "===== Library Menu =====" << endl;
        cout << " 1. Search by book ID (3 ways)" << endl;
        cout << " 2. Search by title" << endl;
        cout << " 3. Borrow a book" << endl;
        cout << " 4. Return a book" << endl;
        cout << " 5. Add a book" << endl;
        cout << " 6. Remove a book" << endl;
        cout << " 7. Sort books (3 ways)" << endl;
        cout << " 8. Library stats" << endl;
        cout << " 9. Scale-up timing test" << endl;
        cout << "10. Edit a book" << endl;
        cout << "11. Manage users" << endl;
        cout << " 0. Exit" << endl;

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
            case 7: sortBooks(); break;
            case 8: showStats(); break;
            case 9: scaleTest(); break;
            case 10: editBook(); break;
            case 11: manageUsers(); break;
            case 0: cout << "Goodbye!" << endl; return 0;
            default: cout << "Please pick a number from the menu." << endl;
        }
    }
    return 0;
}
