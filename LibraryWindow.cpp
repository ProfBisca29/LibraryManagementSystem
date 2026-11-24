// LibraryWindow.cpp
// Program 3: the window version of the library, made with Qt Widgets.
//
// It uses the SAME data structures and algorithms as the command line menu
// (main.cpp), from the same files: Search.h, Sort.h, Dataset.h, User.h,
// Timer.h and Experiment.h. Only the way you use it is different: buttons,
// text boxes and tables instead of typing numbers.
//
// DATA STRUCTURES (same as main.cpp):
//   catalog    std::unordered_map<int, Book>  HASH TABLE of every book, key = book ID
//   idArray    std::vector<int>               UNSORTED ARRAY of book IDs
//   sortedIds  std::vector<int>               SORTED ARRAY of book IDs
//   users      std::unordered_map<int, User>  HASH TABLE of users, key = user ID
//
// THE WINDOW HAS 4 TABS:
//   Books           search by ID (3 ways) or title, add, edit, remove, borrow, return
//   Sort            sort by book ID 3 ways and compare the times
//   Users           add, edit, remove users
//   Scale-up test   runs every search and sort from 10k up to 1M books
//
// HOW THE BUTTONS WORK (Qt "signals and slots"):
//   connect(button, &QPushButton::clicked, this, [this]() { searchById(); });
//   means: when the button sends its "clicked" signal, run searchById().

#include <QApplication>
#include <QComboBox>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMainWindow>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <chrono>
#include <fstream>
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

// Turns a number like 1100000 into text like "1,100,000".
QString withCommas(long long number) {
    QString text = QLocale(QLocale::English).toString(number);
    return text;
}

// Turns a time in microseconds into text like "2.50 ms" (uses formatTime from Timer.h).
QString timeText(double microseconds) {
    QString text = QString::fromStdString(formatTime(microseconds));
    return text;
}

class LibraryWindow : public QMainWindow {
public:
    LibraryWindow();
    bool loadedOk() const { return catalog.size() > 0; }

private:
    // ---------- the data ----------
    std::unordered_map<int, Book> catalog;  // HASH TABLE of every book
    std::vector<int> idArray;               // UNSORTED ARRAY of book IDs
    std::vector<int> sortedIds;             // SORTED ARRAY of book IDs
    std::unordered_map<int, User> users;    // HASH TABLE of users
    int nextBookId = 1;
    int nextUserId = 1;
    int checkedOut = 0;  // how many books are borrowed right now

    // ---------- the parts of the window we need to reach later ----------
    QLineEdit* idBox = nullptr;          // Books tab: type a book ID here
    QLineEdit* titleBox = nullptr;       // Books tab: type part of a title here
    QLabel* bookMessage = nullptr;       // Books tab: search results and times
    QTableWidget* bookTable = nullptr;   // Books tab: the list of books
    QComboBox* sortOrder = nullptr;      // Sort tab: smallest first or largest first
    QSpinBox* sortCount = nullptr;       // Sort tab: how many books to sort
    QLabel* sortMessage = nullptr;       // Sort tab: the three sort times
    QTableWidget* sortTable = nullptr;   // Sort tab: the first books after sorting
    QTableWidget* userTable = nullptr;   // Users tab: the list of users
    QLabel* testMessage = nullptr;       // Scale-up tab: status
    QTableWidget* testTable = nullptr;   // Scale-up tab: the results

    // ---------- setting up ----------
    void loadData();
    QWidget* makeBooksTab();
    QWidget* makeSortTab();
    QWidget* makeUsersTab();
    QWidget* makeTestTab();

    // ---------- Books tab ----------
    void searchById();
    void searchByTitle();
    void addBook();
    void editBook();
    void removeBook();
    void borrowBook();
    void returnBook();

    // ---------- other tabs ----------
    void sortBooks();
    void addUser();
    void editUser();
    void removeUser();
    void runTest();

    // ---------- helpers ----------
    QTableWidget* makeTable(QStringList columns);
    QPushButton* makeButton(QString text, QHBoxLayout* row);
    void showBooks(QTableWidget* table, const std::vector<int>& ids);
    void showUsers();
    void updateStatusBar();
    int selectedId(QTableWidget* table);
    QString statusText(const Book& book);
};

// ==================== setting up ====================

LibraryWindow::LibraryWindow() {
    setWindowTitle("Library Management System");
    resize(1100, 720);

    loadData();
    if (!loadedOk()) {
        return;  // main() shows the error
    }

    // The 4 tabs
    QTabWidget* tabs = new QTabWidget();
    tabs->addTab(makeBooksTab(), "Books");
    tabs->addTab(makeSortTab(), "Sort");
    tabs->addTab(makeUsersTab(), "Users");
    tabs->addTab(makeTestTab(), "Scale-up test");
    setCentralWidget(tabs);

    // Start by showing the first 50 books in the file
    std::vector<int> firstBooks(idArray.begin(), idArray.begin() + std::min<size_t>(50, idArray.size()));
    showBooks(bookTable, firstBooks);
    showUsers();
    updateStatusBar();
}

// Loads library_1M.csv into the hash table and the unsorted array,
// then makes the sorted array with our merge sort. Same as main.cpp.
void LibraryWindow::loadData() {
    auto start = std::chrono::steady_clock::now();
    std::vector<Book> books = loadLibrary(std::string(DATA_DIR) + "/library_1M.csv");
    for (Book& book : books) {
        catalog[book.bookId] = book;     // HASH TABLE INSERT: O(1)
        idArray.push_back(book.bookId);  // UNSORTED ARRAY INSERT: O(1)
        if (book.bookId >= nextBookId) {
            nextBookId = book.bookId + 1;
        }
    }
    sortedIds = idArray;
    mergeSort(sortedIds, true);  // SORTED ARRAY, made with our merge sort
    double loadTime = microsecondsSince(start);

    // A few starting users, so you can borrow books right away
    std::vector<std::string> names = {"Sarem Mahmood", "Sergio Alegre", "Andrew"};
    for (const std::string& name : names) {
        User user;
        user.userId = nextUserId;
        user.name = name;
        users[user.userId] = user;
        nextUserId++;
    }

    statusBar()->showMessage("Loaded " + withCommas(catalog.size()) + " books in " + timeText(loadTime), 8000);
}

QWidget* LibraryWindow::makeBooksTab() {
    QWidget* tab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(tab);

    // Row 1: search by ID
    QHBoxLayout* idRow = new QHBoxLayout();
    idRow->addWidget(new QLabel("Book ID:"));
    idBox = new QLineEdit();
    idBox->setPlaceholderText("for example 2");
    idRow->addWidget(idBox);
    QPushButton* idButton = makeButton("Search by ID (3 ways)", idRow);
    layout->addLayout(idRow);

    // Row 2: search by title
    QHBoxLayout* titleRow = new QHBoxLayout();
    titleRow->addWidget(new QLabel("Title:"));
    titleBox = new QLineEdit();
    titleBox->setPlaceholderText("for example harry potter");
    titleRow->addWidget(titleBox);
    QPushButton* titleButton = makeButton("Search by title", titleRow);
    layout->addLayout(titleRow);

    // The message with search results and times
    bookMessage = new QLabel("Search for a book, or click a book in the list to edit, remove, borrow or return it.");
    bookMessage->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    bookMessage->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(bookMessage);

    // The list of books
    bookTable = makeTable({"Book ID", "Title", "Author", "Year", "Status"});
    layout->addWidget(bookTable);

    // Row 3: buttons for the selected book
    QHBoxLayout* buttonRow = new QHBoxLayout();
    QPushButton* addButton = makeButton("Add book", buttonRow);
    QPushButton* editButton = makeButton("Edit selected", buttonRow);
    QPushButton* removeButton = makeButton("Remove selected", buttonRow);
    QPushButton* borrowButton = makeButton("Borrow selected", buttonRow);
    QPushButton* returnButton = makeButton("Return selected", buttonRow);
    layout->addLayout(buttonRow);

    // SIGNALS AND SLOTS: when a button is clicked (or Enter is pressed), run the function
    connect(idButton, &QPushButton::clicked, this, [this]() { searchById(); });
    connect(idBox, &QLineEdit::returnPressed, this, [this]() { searchById(); });
    connect(titleButton, &QPushButton::clicked, this, [this]() { searchByTitle(); });
    connect(titleBox, &QLineEdit::returnPressed, this, [this]() { searchByTitle(); });
    connect(addButton, &QPushButton::clicked, this, [this]() { addBook(); });
    connect(editButton, &QPushButton::clicked, this, [this]() { editBook(); });
    connect(removeButton, &QPushButton::clicked, this, [this]() { removeBook(); });
    connect(borrowButton, &QPushButton::clicked, this, [this]() { borrowBook(); });
    connect(returnButton, &QPushButton::clicked, this, [this]() { returnBook(); });

    return tab;
}

QWidget* LibraryWindow::makeSortTab() {
    QWidget* tab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(tab);

    QHBoxLayout* row = new QHBoxLayout();
    row->addWidget(new QLabel("Sort:"));
    sortOrder = new QComboBox();
    sortOrder->addItem("Book ID, smallest to largest");
    sortOrder->addItem("Book ID, largest to smallest");
    row->addWidget(sortOrder);
    row->addWidget(new QLabel("How many books:"));
    sortCount = new QSpinBox();
    sortCount->setRange(1, (int)idArray.size());
    sortCount->setValue(std::min(100000, (int)idArray.size()));
    sortCount->setSingleStep(10000);
    sortCount->setGroupSeparatorShown(true);
    row->addWidget(sortCount);
    QPushButton* sortButton = makeButton("Sort 3 ways", row);
    row->addStretch();
    layout->addLayout(row);

    sortMessage = new QLabel("Insertion sort only runs on " + withCommas(INSERTION_LIMIT)
                             + " books or fewer, because it's O(n^2).");
    sortMessage->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    layout->addWidget(sortMessage);

    sortTable = makeTable({"Book ID", "Title", "Author", "Year", "Status"});
    layout->addWidget(sortTable);

    connect(sortButton, &QPushButton::clicked, this, [this]() { sortBooks(); });
    return tab;
}

QWidget* LibraryWindow::makeUsersTab() {
    QWidget* tab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(tab);

    userTable = makeTable({"User ID", "Name", "Email", "Books out"});
    layout->addWidget(userTable);

    QHBoxLayout* row = new QHBoxLayout();
    QPushButton* addButton = makeButton("Add user", row);
    QPushButton* editButton = makeButton("Edit selected", row);
    QPushButton* removeButton = makeButton("Remove selected", row);
    layout->addLayout(row);

    connect(addButton, &QPushButton::clicked, this, [this]() { addUser(); });
    connect(editButton, &QPushButton::clicked, this, [this]() { editUser(); });
    connect(removeButton, &QPushButton::clicked, this, [this]() { removeUser(); });
    return tab;
}

QWidget* LibraryWindow::makeTestTab() {
    QWidget* tab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(tab);

    QHBoxLayout* row = new QHBoxLayout();
    QPushButton* runButton = makeButton("Run scale-up test", row);
    row->addStretch();
    layout->addLayout(row);

    testMessage = new QLabel("Runs every search and sort at 10,000, 50,000, 100,000, 500,000 and "
                             "1,000,000 books.\nThe results are also saved to data/results.csv. "
                             "It takes about a minute, and the window freezes while it runs.");
    layout->addWidget(testMessage);

    testTable = makeTable({"Books", "Algorithm", "Big-O", "Time"});
    layout->addWidget(testTable);

    connect(runButton, &QPushButton::clicked, this, [this]() { runTest(); });
    return tab;
}

// ==================== Books tab ====================

// Search by book ID three ways and compare the times. Same as option 1 in main.cpp.
void LibraryWindow::searchById() {
    bool isNumber = false;
    int id = idBox->text().toInt(&isNumber);
    if (!isNumber) {
        bookMessage->setText("Please type a book ID (a number).");
        return;
    }

    // Each search is too fast to time once, so we run it 100 times and take the average.
    const int repeats = 100;
    volatile int target = id;  // makes the computer really redo the search every time
    int linearSpot = -1;
    int binarySpot = -1;
    bool inHashTable = false;

    // LINEAR SEARCH on the unsorted array: O(n)
    auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < repeats; i++) {
        linearSpot = linearSearch(idArray, target);
    }
    double linearTime = microsecondsSince(start) / repeats;

    // BINARY SEARCH on the sorted array: O(log n)
    start = std::chrono::steady_clock::now();
    for (int i = 0; i < repeats; i++) {
        binarySpot = binarySearch(sortedIds, target);
    }
    double binaryTime = microsecondsSince(start) / repeats;

    // HASH TABLE lookup: O(1)
    start = std::chrono::steady_clock::now();
    for (int i = 0; i < repeats; i++) {
        int key = target;
        inHashTable = catalog.count(key) > 0;
    }
    double hashTime = microsecondsSince(start) / repeats;

    QString message;
    if (inHashTable) {
        message = "Found book #" + QString::number(id) + ". Average time per search (100 runs each):\n";
        showBooks(bookTable, {id});
    } else {
        message = "No book with ID " + QString::number(id) + ". Average time per search (100 runs each):\n";
        showBooks(bookTable, {});
    }
    message += "  Linear search  (unsorted array, O(n)):    " + timeText(linearTime);
    if (linearSpot != -1) {
        message += "   (position " + withCommas(linearSpot) + ")";
    }
    message += "\n  Binary search  (sorted array, O(log n)):  " + timeText(binaryTime);
    if (binarySpot != -1) {
        message += "   (position " + withCommas(binarySpot) + ")";
    }
    message += "\n  Hash table     (unordered_map, O(1)):     " + timeText(hashTime);
    bookMessage->setText(message);
}

// Search by title with a linear search, O(n). Same as main.cpp.
void LibraryWindow::searchByTitle() {
    std::string text = titleBox->text().toLower().toStdString();
    if (text == "") {
        bookMessage->setText("Please type part of a title.");
        return;
    }

    std::vector<int> matches;
    int totalMatches = 0;

    auto start = std::chrono::steady_clock::now();
    for (auto& entry : catalog) {  // LINEAR SEARCH: check every book, O(n)
        std::string title = QString::fromStdString(entry.second.title).toLower().toStdString();
        if (title.find(text) != std::string::npos) {
            totalMatches++;
            if (matches.size() < 100) {
                matches.push_back(entry.first);  // keep the first 100 to show
            }
        }
    }
    double timeTaken = microsecondsSince(start);

    showBooks(bookTable, matches);
    bookMessage->setText("Found " + withCommas(totalMatches) + " books (showing up to 100).\n"
                         "Linear search through " + withCommas(catalog.size()) + " books took "
                         + timeText(timeTaken) + ".");
}

// Add a book to all three structures and time each one.
void LibraryWindow::addBook() {
    bool ok = false;
    QString title = QInputDialog::getText(this, "Add book", "Title:", QLineEdit::Normal, "", &ok);
    if (!ok || title.trimmed() == "") {
        return;
    }
    QString author = QInputDialog::getText(this, "Add book", "Author:", QLineEdit::Normal, "", &ok);
    if (!ok) {
        return;
    }
    int year = QInputDialog::getInt(this, "Add book", "Year:", 2026, 0, 3000, 1, &ok);
    if (!ok) {
        return;
    }

    Book book;
    book.bookId = nextBookId;
    nextBookId++;
    book.title = title.toStdString();
    book.author = author.toStdString();
    book.year = year;

    // HASH TABLE INSERT: O(1)
    auto start = std::chrono::steady_clock::now();
    catalog[book.bookId] = book;
    double hashTime = microsecondsSince(start);

    // UNSORTED ARRAY INSERT: add to the end, O(1)
    start = std::chrono::steady_clock::now();
    idArray.push_back(book.bookId);
    double unsortedTime = microsecondsSince(start);

    // SORTED ARRAY INSERT: O(n), everything after the spot shifts over
    start = std::chrono::steady_clock::now();
    insertSorted(sortedIds, book.bookId);
    double sortedTime = microsecondsSince(start);

    showBooks(bookTable, {book.bookId});
    bookMessage->setText("Added book #" + QString::number(book.bookId) + ".\n"
                         "  Hash table insert      (O(1)):  " + timeText(hashTime) + "\n"
                         "  Unsorted array insert  (O(1)):  " + timeText(unsortedTime) + "\n"
                         "  Sorted array insert    (O(n)):  " + timeText(sortedTime));
    updateStatusBar();
}

// Change the selected book's title, author or year. Finding it is a hash table lookup, O(1).
void LibraryWindow::editBook() {
    int id = selectedId(bookTable);
    if (id == -1) {
        return;
    }
    Book& book = catalog[id];
    bool ok = false;
    QString title = QInputDialog::getText(this, "Edit book", "Title:", QLineEdit::Normal,
                                          QString::fromStdString(book.title), &ok);
    if (!ok) {
        return;
    }
    QString author = QInputDialog::getText(this, "Edit book", "Author:", QLineEdit::Normal,
                                           QString::fromStdString(book.author), &ok);
    if (!ok) {
        return;
    }
    int year = QInputDialog::getInt(this, "Edit book", "Year:", book.year, 0, 3000, 1, &ok);
    if (!ok) {
        return;
    }
    if (title.trimmed() != "") {
        book.title = title.toStdString();
    }
    book.author = author.toStdString();
    book.year = year;

    showBooks(bookTable, {id});
    bookMessage->setText("Updated book #" + QString::number(id) + ".");
}

// Remove the selected book from all three structures and time each one.
void LibraryWindow::removeBook() {
    int id = selectedId(bookTable);
    if (id == -1) {
        return;
    }
    if (catalog[id].borrowedBy != "") {
        QMessageBox::information(this, "Remove book", "That book is checked out. Return it first.");
        return;
    }
    QString title = QString::fromStdString(catalog[id].title);
    if (QMessageBox::question(this, "Remove book", "Remove \"" + title + "\"?") != QMessageBox::Yes) {
        return;
    }

    // HASH TABLE DELETE: O(1)
    auto start = std::chrono::steady_clock::now();
    catalog.erase(id);
    double hashTime = microsecondsSince(start);

    // UNSORTED ARRAY DELETE: linear search to find it, then shift, O(n)
    start = std::chrono::steady_clock::now();
    removeUnsorted(idArray, id);
    double unsortedTime = microsecondsSince(start);

    // SORTED ARRAY DELETE: binary search to find it, then shift, O(n)
    start = std::chrono::steady_clock::now();
    removeSorted(sortedIds, id);
    double sortedTime = microsecondsSince(start);

    bookTable->removeRow(bookTable->currentRow());
    bookMessage->setText("Removed book #" + QString::number(id) + ": " + title + "\n"
                         "  Hash table delete      (O(1)):  " + timeText(hashTime) + "\n"
                         "  Unsorted array delete  (O(n)):  " + timeText(unsortedTime) + "\n"
                         "  Sorted array delete    (O(n)):  " + timeText(sortedTime));
    updateStatusBar();
}

// Check the selected book out to a user.
void LibraryWindow::borrowBook() {
    int id = selectedId(bookTable);
    if (id == -1) {
        return;
    }
    Book& book = catalog[id];
    if (book.borrowedBy != "") {
        QMessageBox::information(this, "Borrow book", "That book is already checked out.");
        return;
    }
    if (users.size() == 0) {
        QMessageBox::information(this, "Borrow book", "There are no users. Add one in the Users tab.");
        return;
    }

    // Make a list like "1 - Sarem Mahmood" to pick from
    QStringList choices;
    for (int userId = 1; userId < nextUserId; userId++) {
        if (users.count(userId) > 0) {
            choices << QString::number(userId) + " - " + QString::fromStdString(users[userId].name);
        }
    }
    bool ok = false;
    QString choice = QInputDialog::getItem(this, "Borrow book", "Who is borrowing it?", choices, 0, false, &ok);
    if (!ok) {
        return;
    }
    int userId = choice.section(" - ", 0, 0).toInt();  // the number before " - "

    book.borrowedBy = std::to_string(userId);
    users[userId].booksOut++;
    checkedOut++;
    showBooks(bookTable, {id});
    showUsers();
    bookMessage->setText(QString::fromStdString(users[userId].name) + " borrowed: "
                         + QString::fromStdString(book.title));
    updateStatusBar();
}

// Check the selected book back in.
void LibraryWindow::returnBook() {
    int id = selectedId(bookTable);
    if (id == -1) {
        return;
    }
    Book& book = catalog[id];
    if (book.borrowedBy == "") {
        QMessageBox::information(this, "Return book", "That book isn't checked out.");
        return;
    }
    int userId = QString::fromStdString(book.borrowedBy).toInt();
    if (users.count(userId) > 0) {
        users[userId].booksOut--;
    }
    book.borrowedBy = "";
    checkedOut--;
    showBooks(bookTable, {id});
    showUsers();
    bookMessage->setText("Returned: " + QString::fromStdString(book.title));
    updateStatusBar();
}

// ==================== Sort tab ====================

// Sort by book ID three ways and compare the times. Same as option 2 in main.cpp.
void LibraryWindow::sortBooks() {
    bool ascending = (sortOrder->currentIndex() == 0);
    int n = std::min(sortCount->value(), (int)idArray.size());
    std::vector<int> unsorted(idArray.begin(), idArray.begin() + n);

    QApplication::setOverrideCursor(Qt::WaitCursor);  // show the "busy" cursor while sorting

    // MERGE SORT: O(n log n)
    std::vector<int> mergeResult = unsorted;
    auto start = std::chrono::steady_clock::now();
    mergeSort(mergeResult, ascending);
    double mergeTime = microsecondsSince(start);

    // QUICK SORT: O(n log n) on average
    std::vector<int> quickResult = unsorted;
    start = std::chrono::steady_clock::now();
    quickSort(quickResult, ascending);
    double quickTime = microsecondsSince(start);

    // INSERTION SORT: O(n^2), only on smaller sizes
    QString insertionText = "skipped, too slow for " + withCommas(n) + " books (try "
                            + withCommas(INSERTION_LIMIT) + " or fewer)";
    if (n <= INSERTION_LIMIT) {
        std::vector<int> insertionResult = unsorted;
        start = std::chrono::steady_clock::now();
        insertionSort(insertionResult, ascending);
        insertionText = timeText(microsecondsSince(start));
    }

    QApplication::restoreOverrideCursor();

    QString check = "WARNING: a sort result is out of order!";
    if (isSorted(mergeResult, ascending) && isSorted(quickResult, ascending)) {
        check = "Checked: the books are in the right order.";
    }
    sortMessage->setText("Sorted " + withCommas(n) + " books:\n"
                         "  Merge sort      (O(n log n)):  " + timeText(mergeTime) + "\n"
                         "  Quick sort      (O(n log n)):  " + timeText(quickTime) + "\n"
                         "  Insertion sort  (O(n^2)):      " + insertionText + "\n" + check
                         + " First 100 books after sorting:");

    std::vector<int> firstBooks(mergeResult.begin(), mergeResult.begin() + std::min(100, n));
    showBooks(sortTable, firstBooks);
}

// ==================== Users tab ====================

void LibraryWindow::addUser() {
    bool ok = false;
    QString name = QInputDialog::getText(this, "Add user", "Name:", QLineEdit::Normal, "", &ok);
    if (!ok || name.trimmed() == "") {
        return;
    }
    QString email = QInputDialog::getText(this, "Add user", "Email (optional):", QLineEdit::Normal, "", &ok);
    if (!ok) {
        return;
    }
    User user;
    user.userId = nextUserId;
    nextUserId++;
    user.name = name.toStdString();
    user.email = email.toStdString();
    users[user.userId] = user;  // HASH TABLE INSERT: O(1)
    showUsers();
    updateStatusBar();
}

void LibraryWindow::editUser() {
    int id = selectedId(userTable);
    if (id == -1) {
        return;
    }
    User& user = users[id];
    bool ok = false;
    QString name = QInputDialog::getText(this, "Edit user", "Name:", QLineEdit::Normal,
                                         QString::fromStdString(user.name), &ok);
    if (!ok) {
        return;
    }
    QString email = QInputDialog::getText(this, "Edit user", "Email:", QLineEdit::Normal,
                                          QString::fromStdString(user.email), &ok);
    if (!ok) {
        return;
    }
    if (name.trimmed() != "") {
        user.name = name.toStdString();
    }
    user.email = email.toStdString();
    showUsers();
}

void LibraryWindow::removeUser() {
    int id = selectedId(userTable);
    if (id == -1) {
        return;
    }
    if (users[id].booksOut > 0) {
        QMessageBox::information(this, "Remove user", "This user still has books out. They need to return them first.");
        return;
    }
    QString name = QString::fromStdString(users[id].name);
    if (QMessageBox::question(this, "Remove user", "Remove " + name + "?") != QMessageBox::Yes) {
        return;
    }
    users.erase(id);  // HASH TABLE DELETE: O(1)
    showUsers();
    updateStatusBar();
}

// ==================== Scale-up test tab ====================

// Runs the same scale-up test as option 7 in main.cpp, then shows data/results.csv in the table.
void LibraryWindow::runTest() {
    testMessage->setText("Running... the window will freeze for about a minute.");
    QApplication::processEvents();  // draw the message before the test starts
    QApplication::setOverrideCursor(Qt::WaitCursor);

    std::string resultsPath = std::string(DATA_DIR) + "/results.csv";
    runScaleTest(idArray, resultsPath);

    QApplication::restoreOverrideCursor();

    // Read the results file back and put each line in the table
    testTable->setRowCount(0);
    std::ifstream file(resultsPath);
    std::string line;
    std::getline(file, line);  // skip the header row
    while (std::getline(file, line)) {
        QStringList fields = QString::fromStdString(line).split(",");  // Books,Algorithm,BigO,Microseconds
        if (fields.size() != 4) {
            continue;
        }
        int row = testTable->rowCount();
        testTable->insertRow(row);
        testTable->setItem(row, 0, new QTableWidgetItem(withCommas(fields[0].toLongLong())));
        testTable->setItem(row, 1, new QTableWidgetItem(fields[1]));
        testTable->setItem(row, 2, new QTableWidgetItem(fields[2]));
        testTable->setItem(row, 3, new QTableWidgetItem(timeText(fields[3].toDouble())));
    }
    testMessage->setText("Done. These results are also saved in data/results.csv.");
}

// ==================== helpers ====================

// Makes a table that can't be typed in, where clicking selects a whole row.
QTableWidget* LibraryWindow::makeTable(QStringList columns) {
    QTableWidget* table = new QTableWidget(0, columns.size());
    table->setHorizontalHeaderLabels(columns);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);  // the name/title column fills the space
    return table;
}

// Makes a button and puts it in a row.
QPushButton* LibraryWindow::makeButton(QString text, QHBoxLayout* row) {
    QPushButton* button = new QPushButton(text);
    row->addWidget(button);
    return button;
}

// Fills a table with the books that have these IDs (looked up in the hash table).
void LibraryWindow::showBooks(QTableWidget* table, const std::vector<int>& ids) {
    table->setRowCount(0);
    for (int id : ids) {
        if (catalog.count(id) == 0) {
            continue;
        }
        const Book& book = catalog[id];
        int row = table->rowCount();
        table->insertRow(row);
        table->setItem(row, 0, new QTableWidgetItem(QString::number(book.bookId)));
        table->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(book.title)));
        table->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(book.author)));
        table->setItem(row, 3, new QTableWidgetItem(QString::number(book.year)));
        table->setItem(row, 4, new QTableWidgetItem(statusText(book)));
    }
    if (table->rowCount() == 1) {
        table->selectRow(0);  // one result: select it so the buttons work right away
    }
}

// Fills the Users table, in order of user ID.
void LibraryWindow::showUsers() {
    userTable->setRowCount(0);
    for (int id = 1; id < nextUserId; id++) {
        if (users.count(id) == 0) {
            continue;
        }
        const User& user = users[id];
        int row = userTable->rowCount();
        userTable->insertRow(row);
        userTable->setItem(row, 0, new QTableWidgetItem(QString::number(user.userId)));
        userTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(user.name)));
        userTable->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(user.email)));
        userTable->setItem(row, 3, new QTableWidgetItem(QString::number(user.booksOut)));
    }
}

// The bar at the bottom of the window: books, checked out, users.
void LibraryWindow::updateStatusBar() {
    QString text = withCommas(catalog.size()) + " books   |   " + withCommas(checkedOut)
                   + " checked out   |   " + withCommas(users.size()) + " users";
    statusBar()->showMessage(text);
}

// Returns the ID in the first column of the selected row, or -1 if nothing is selected.
int LibraryWindow::selectedId(QTableWidget* table) {
    int row = table->currentRow();
    if (row < 0 || table->item(row, 0) == nullptr) {
        QMessageBox::information(this, "Library", "Click a row in the list first.");
        return -1;
    }
    int id = table->item(row, 0)->text().toInt();
    return id;
}

// "Available" or "Borrowed by Sergio Alegre"
QString LibraryWindow::statusText(const Book& book) {
    QString text = "Available";
    if (book.borrowedBy != "") {
        int userId = QString::fromStdString(book.borrowedBy).toInt();
        QString name = "user #" + QString::fromStdString(book.borrowedBy);
        if (users.count(userId) > 0) {
            name = QString::fromStdString(users[userId].name);
        }
        text = "Borrowed by " + name;
    }
    return text;
}

// ==================== start of the program ====================

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    LibraryWindow window;
    if (!window.loadedOk()) {
        QMessageBox::critical(nullptr, "Library",
                              "Couldn't read data/library_1M.csv. Run generate_dataset first.");
        return 1;
    }
    window.show();
    return app.exec();  // keeps the window open and waits for clicks
}
