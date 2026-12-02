// LibraryWindow.cpp
// The window version of the library (front end), made with Qt Widgets.
//
// It uses the SAME data structures and algorithms as the command line menu
// (main.cpp), from the same files: Search.h, Sort.h, Dataset.h, Timer.h and
// Experiment.h. Every change you make here (add, edit, remove, borrow, return)
// is saved back to data/library_1M.csv, so the front end is connected to the file.
//
// DATA STRUCTURES (same as main.cpp):
//   catalog    std::unordered_map<int, Book>  HASH TABLE of every book, key = book ID
//   idArray    std::vector<int>               UNSORTED ARRAY of book IDs (the file's order)
//   sortedIds  std::vector<int>               SORTED ARRAY of book IDs
//
// THE WINDOW HAS 3 TABS:
//   Books           search by ID (3 ways), IDs starting with some digits, or title,
//                   then add, edit, remove, borrow or return the book you click
//   Sort            sort by book ID 4 ways and compare the times
//   Scale-up test   times everything from 10k to 1M books, keeps the last 25 runs
//
// HOW THE BUTTONS WORK (Qt "signals and slots"):
//   connect(button, &QPushButton::clicked, this, &LibraryWindow::searchById);
//   means: when the button sends its "clicked" signal, run searchById().

#include <QApplication>
#include <QBrush>
#include <QColor>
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

#include <chrono>
#include <string>
#include <unordered_map>
#include <vector>

#include "Book.h"
#include "Dataset.h"
#include "Experiment.h"
#include "Search.h"
#include "Sort.h"
#include "Timer.h"

const std::string LIBRARY_FILE = std::string(DATA_DIR) + "/library_1M.csv";
const std::string BACKUP_FILE = std::string(DATA_DIR) + "/library_1M_backup.csv";
const std::string RESULTS_FILE = std::string(DATA_DIR) + "/results.csv";
const std::string HISTORY_FILE = std::string(DATA_DIR) + "/results_history.csv";

const double INSERTION_SECONDS = 10;  // insertion sort gets 10 seconds before it gives up

// Turns a number like 1100000 into text like "1,100,000".
QString withCommas(long long number) {
    QString text = QLocale(QLocale::English).toString(number);
    return text;
}

// Returns the first n IDs of a list (or all of them if there are fewer than n).
std::vector<int> firstN(const std::vector<int>& ids, int n) {
    std::vector<int> result;
    for (int i = 0; i < n && i < (int)ids.size(); i++) {
        result.push_back(ids[i]);
    }
    return result;
}

// Turns a time in microseconds into text like "2.50 ms" (uses formatTime from Timer.h).
QString timeText(double microseconds) {
    QString text = QString::fromStdString(formatTime(microseconds));
    return text;
}

// Always shows the time in microseconds, like "2310.45 microseconds".
// Used for add and remove so all three times are in the same unit and easy to compare.
QString microText(double microseconds) {
    QString text = QString::number(microseconds, 'f', 2) + " microseconds";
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
    int nextBookId = 1;
    int borrowedCount = 0;                  // how many books are borrowed right now
    std::vector<ResultRow> history;         // every scale-up test result, from results_history.csv

    // ---------- the parts of the window we need to reach later ----------
    QLineEdit* idBox = nullptr;            // Books tab: type a book ID (or its first digits)
    QLineEdit* titleBox = nullptr;         // Books tab: type part of a title
    QLabel* bookMessage = nullptr;         // Books tab: results and times
    QTableWidget* bookTable = nullptr;     // Books tab: the list of books
    QPushButton* editButton = nullptr;
    QPushButton* removeButton = nullptr;
    QPushButton* borrowButton = nullptr;
    QPushButton* returnButton = nullptr;
    QComboBox* sortOrder = nullptr;        // Sort tab: smallest first or largest first
    QSpinBox* sortCount = nullptr;         // Sort tab: how many books to sort
    QLabel* sortMessage = nullptr;         // Sort tab: the sort times
    QTableWidget* sortTable = nullptr;     // Sort tab: the first books after sorting
    QLabel* testMessage = nullptr;         // Scale-up tab: latest run time
    QComboBox* runPicker = nullptr;        // Scale-up tab: pick one of the last 25 runs
    QTableWidget* testTable = nullptr;     // Scale-up tab: the results of that run

    // ---------- setting up ----------
    void loadData();
    QWidget* makeBooksTab();
    QWidget* makeSortTab();
    QWidget* makeTestTab();

    // ---------- Books tab ----------
    void searchById();
    void searchByPrefix();
    void searchByTitle();
    void showFirstBooks();
    void addBook();
    void editBook();
    void removeBook();
    void borrowBook();
    void returnBook();
    void saveData();
    void updateButtons();

    // ---------- other tabs ----------
    void sortBooks();
    void runTest();
    void refreshRuns();
    void showRun();

    // ---------- helpers ----------
    QTableWidget* makeTable(QStringList columns);
    QPushButton* makeButton(QString text, QHBoxLayout* row);
    void showBooks(QTableWidget* table, const std::vector<int>& ids);
    void setRow(QTableWidget* table, int row, const Book& book);
    int selectedId();
    void updateStatusBar();
};

// ==================== setting up ====================

LibraryWindow::LibraryWindow() {
    setWindowTitle("Library Management System");
    resize(1150, 740);

    loadData();
    if (!loadedOk()) {
        return;  // main() shows the error
    }

    QTabWidget* tabs = new QTabWidget();
    tabs->addTab(makeBooksTab(), "Books");
    tabs->addTab(makeSortTab(), "Sort");
    tabs->addTab(makeTestTab(), "Scale-up test");
    setCentralWidget(tabs);

    showFirstBooks();
    refreshRuns();
    updateStatusBar();
}

// Loads library_1M.csv into the hash table and the unsorted array,
// then makes the sorted array with our merge sort. Same as main.cpp.
void LibraryWindow::loadData() {
    std::vector<Book> books = loadLibrary(LIBRARY_FILE);
    for (Book& book : books) {
        catalog[book.bookId] = book;     // HASH TABLE INSERT: O(1)
        idArray.push_back(book.bookId);  // UNSORTED ARRAY INSERT: O(1)
        if (book.bookId >= nextBookId) {
            nextBookId = book.bookId + 1;
        }
        if (book.borrowedBy != "") {
            borrowedCount++;  // borrowed books stay borrowed, because we save them in the file
        }
    }
    sortedIds = idArray;
    mergeSort(sortedIds);  // SORTED ARRAY, made with our merge sort
    if (loadedOk()) {
        backupOnce(LIBRARY_FILE, BACKUP_FILE);  // keep a copy of the original file, just in case
    }
}

QWidget* LibraryWindow::makeBooksTab() {
    QWidget* tab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(tab);

    // Row 1: search by ID, or by the first digits of the ID
    QHBoxLayout* idRow = new QHBoxLayout();
    idRow->addWidget(new QLabel("Book ID:"));
    idBox = new QLineEdit();
    idBox->setPlaceholderText("start typing an ID, like 87 (press Enter to time the 3 searches)");
    idRow->addWidget(idBox);
    QPushButton* idButton = makeButton("Search by ID (3 ways)", idRow);
    QPushButton* prefixButton = makeButton("IDs starting with this", idRow);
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

    // Row 3: buttons
    QHBoxLayout* buttonRow = new QHBoxLayout();
    QPushButton* showButton = makeButton("Show first 100 books", buttonRow);
    QPushButton* addButton = makeButton("Add book", buttonRow);
    editButton = makeButton("Edit selected", buttonRow);
    removeButton = makeButton("Remove selected", buttonRow);
    borrowButton = makeButton("Borrow selected", buttonRow);
    returnButton = makeButton("Return selected", buttonRow);
    layout->addLayout(buttonRow);

    // SIGNALS AND SLOTS: when a button is clicked (or Enter is pressed), run the function
    connect(idButton, &QPushButton::clicked, this, &LibraryWindow::searchById);
    connect(idBox, &QLineEdit::returnPressed, this, &LibraryWindow::searchById);
    connect(prefixButton, &QPushButton::clicked, this, &LibraryWindow::searchByPrefix);
    // LIVE SEARCH: every time a digit is typed or deleted (backspace), redo the prefix search.
    // Typing 23452 then pressing backspace shows every ID starting with 2345, then 234, and so on.
    connect(idBox, &QLineEdit::textEdited, this, &LibraryWindow::searchByPrefix);
    connect(titleButton, &QPushButton::clicked, this, &LibraryWindow::searchByTitle);
    connect(titleBox, &QLineEdit::returnPressed, this, &LibraryWindow::searchByTitle);
    connect(showButton, &QPushButton::clicked, this, &LibraryWindow::showFirstBooks);
    connect(addButton, &QPushButton::clicked, this, &LibraryWindow::addBook);
    connect(editButton, &QPushButton::clicked, this, &LibraryWindow::editBook);
    connect(removeButton, &QPushButton::clicked, this, &LibraryWindow::removeBook);
    connect(borrowButton, &QPushButton::clicked, this, &LibraryWindow::borrowBook);
    connect(returnButton, &QPushButton::clicked, this, &LibraryWindow::returnBook);
    // When you click a different book, turn the buttons on or off to match it
    connect(bookTable, &QTableWidget::itemSelectionChanged, this, &LibraryWindow::updateButtons);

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
    sortCount->setValue(100000);  // the spin box keeps it within the range on its own
    sortCount->setSingleStep(10000);
    sortCount->setGroupSeparatorShown(true);
    row->addWidget(sortCount);
    QPushButton* sortButton = makeButton("Sort 4 ways", row);
    row->addStretch();
    layout->addLayout(row);

    sortMessage = new QLabel("Runs merge sort, quick sort, radix sort and insertion sort on the same books.\n"
                             "Insertion sort gets 10 seconds. If it isn't done by then, it stops and shows how far it got.");
    sortMessage->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    layout->addWidget(sortMessage);

    sortTable = makeTable({"Book ID", "Title", "Author", "Year", "Status"});
    layout->addWidget(sortTable);

    connect(sortButton, &QPushButton::clicked, this, &LibraryWindow::sortBooks);
    return tab;
}

QWidget* LibraryWindow::makeTestTab() {
    QWidget* tab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(tab);

    QHBoxLayout* row = new QHBoxLayout();
    QPushButton* runButton = makeButton("Run scale-up test", row);
    row->addWidget(new QLabel("   Show run:"));
    runPicker = new QComboBox();
    runPicker->setMinimumWidth(220);
    row->addWidget(runPicker);
    row->addStretch();
    layout->addLayout(row);

    testMessage = new QLabel("Runs every search and sort at 10,000, 50,000, 100,000, 500,000 and 1,000,000 books.\n"
                             "Each run is saved with the date and time. Pick any of the last 25 runs above. "
                             "A run takes less than a minute.");
    layout->addWidget(testMessage);

    testTable = makeTable({"Books", "Algorithm", "Big-O", "Time"});
    layout->addWidget(testTable);

    connect(runButton, &QPushButton::clicked, this, &LibraryWindow::runTest);
    connect(runPicker, &QComboBox::currentIndexChanged, this, &LibraryWindow::showRun);
    return tab;
}

// ==================== Books tab ====================

// Search by book ID three ways and compare the times. Same as main.cpp.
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

// Find every book whose ID starts with the digits in the box, like 87.
// The array is sorted, so the first match is the first occurrence, and we keep all of them.
// This runs on every key press in the ID box, so the list updates as you type or backspace.
void LibraryWindow::searchByPrefix() {
    std::string digits = idBox->text().trimmed().toStdString();
    if (digits == "") {
        showFirstBooks();  // the box is empty again, so go back to the first 100 books
        return;
    }
    auto start = std::chrono::steady_clock::now();
    std::vector<int> matches = findIdsStartingWith(sortedIds, digits);
    double timeTaken = microsecondsSince(start);

    showBooks(bookTable, firstN(matches, 500));
    bookMessage->setText("Found " + withCommas(matches.size()) + " books whose ID starts with "
                         + QString::fromStdString(digits) + " (showing up to 500).\n"
                         "We checked the first digits of every ID in the sorted array: "
                         + timeText(timeTaken) + ".");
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

// Shows the first 100 books in the file, like when the window opens.
void LibraryWindow::showFirstBooks() {
    showBooks(bookTable, firstN(idArray, 100));
    bookMessage->setText("Showing the first 100 books. Search for a book, or click one to edit, remove, borrow or return it.");
}

// Add a book to all three structures, time each one, and save the file.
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

    // Put the new book at the top of the list and select it
    bookTable->insertRow(0);
    setRow(bookTable, 0, book);
    bookTable->selectRow(0);

    bookMessage->setText("Added book #" + QString::number(book.bookId) + ".\n"
                         "  Hash table insert      (O(1)):  " + microText(hashTime) + "\n"
                         "  Unsorted array insert  (O(1)):  " + microText(unsortedTime) + "\n"
                         "  Sorted array insert    (O(n)):  " + microText(sortedTime));
    saveData();
}

// Change the selected book's title, author or year, then save the file.
void LibraryWindow::editBook() {
    int id = selectedId();
    if (id == -1) {
        return;
    }
    Book& book = catalog[id];  // HASH TABLE lookup: O(1)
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

    setRow(bookTable, bookTable->currentRow(), book);  // update just this row, keep the list
    bookMessage->setText("Updated book #" + QString::number(id) + ".");
    saveData();
}

// Remove the selected book from all three structures, time each one, and save the file.
void LibraryWindow::removeBook() {
    int id = selectedId();
    if (id == -1) {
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
                         "  Hash table delete      (O(1)):  " + microText(hashTime) + "\n"
                         "  Unsorted array delete  (O(n)):  " + microText(unsortedTime) + "\n"
                         "  Sorted array delete    (O(n)):  " + microText(sortedTime));
    saveData();
}

// Borrow the selected book. The button is only on when the book is available.
void LibraryWindow::borrowBook() {
    int id = selectedId();
    if (id == -1) {
        return;
    }
    Book& book = catalog[id];
    book.borrowedBy = "yes";
    borrowedCount++;
    setRow(bookTable, bookTable->currentRow(), book);
    bookMessage->setText("Borrowed: " + QString::fromStdString(book.title));
    saveData();
}

// Return the selected book. The button is only on when the book is borrowed.
void LibraryWindow::returnBook() {
    int id = selectedId();
    if (id == -1) {
        return;
    }
    Book& book = catalog[id];
    book.borrowedBy = "";
    borrowedCount--;
    setRow(bookTable, bookTable->currentRow(), book);
    bookMessage->setText("Returned: " + QString::fromStdString(book.title));
    saveData();
}

// Saves every book back to library_1M.csv, so the change is still there next time.
void LibraryWindow::saveData() {
    QApplication::setOverrideCursor(Qt::WaitCursor);
    auto start = std::chrono::steady_clock::now();
    saveCatalog(LIBRARY_FILE, idArray, catalog);
    double timeTaken = microsecondsSince(start);
    QApplication::restoreOverrideCursor();

    bookMessage->setText(bookMessage->text() + "\nSaved to data/library_1M.csv in " + timeText(timeTaken) + ".");
    updateButtons();
    updateStatusBar();
}

// Turns the buttons on or off to match the selected book:
// Borrow only for an available book, Return only for a borrowed one.
void LibraryWindow::updateButtons() {
    bool hasBook = !bookTable->selectedItems().isEmpty();
    bool borrowed = false;
    if (hasBook) {
        int id = bookTable->item(bookTable->currentRow(), 0)->text().toInt();
        borrowed = catalog.count(id) > 0 && catalog[id].borrowedBy != "";
    }
    editButton->setEnabled(hasBook);
    removeButton->setEnabled(hasBook && !borrowed);  // can't remove a borrowed book
    borrowButton->setEnabled(hasBook && !borrowed);
    returnButton->setEnabled(hasBook && borrowed);
}

// ==================== Sort tab ====================

// Sort by book ID four ways and compare the times. Same as main.cpp.
void LibraryWindow::sortBooks() {
    int n = sortCount->value();
    std::vector<int> unsorted(idArray.begin(), idArray.begin() + n);

    sortMessage->setText("Sorting " + withCommas(n) + " books... insertion sort can take up to 10 seconds.");
    QApplication::processEvents();  // show the message before sorting starts
    QApplication::setOverrideCursor(Qt::WaitCursor);

    // MERGE SORT: O(n log n)
    std::vector<int> mergeResult = unsorted;
    auto start = std::chrono::steady_clock::now();
    mergeSort(mergeResult);
    double mergeTime = microsecondsSince(start);

    // QUICK SORT: O(n log n) on average
    std::vector<int> quickResult = unsorted;
    start = std::chrono::steady_clock::now();
    quickSort(quickResult);
    double quickTime = microsecondsSince(start);

    // RADIX SORT: O(d * n)
    std::vector<int> radixResult = unsorted;
    start = std::chrono::steady_clock::now();
    radixSort(radixResult);
    double radixTime = microsecondsSince(start);

    // INSERTION SORT: O(n^2), stops after 10 seconds
    std::vector<int> insertionResult = unsorted;
    start = std::chrono::steady_clock::now();
    int sortedCount = insertionSort(insertionResult, INSERTION_SECONDS);
    double insertionTime = microsecondsSince(start);

    QApplication::restoreOverrideCursor();

    QString insertionText = timeText(insertionTime);
    if (sortedCount < n) {
        insertionText = "didn't finish in 10 seconds, only got through " + withCommas(sortedCount)
                        + " of " + withCommas(n) + " books";
    }
    QString check = "WARNING: a sort result is out of order!";
    if (isSorted(mergeResult) && isSorted(quickResult) && isSorted(radixResult)) {
        check = "Checked: the books are in the right order.";
    }
    sortMessage->setText("Sorted " + withCommas(n) + " books:\n"
                         "  Merge sort      O(n log n):  " + timeText(mergeTime) + "\n"
                         "  Quick sort      O(n log n):  " + timeText(quickTime) + "\n"
                         "  Radix sort      O(d * n):    " + timeText(radixTime) + "\n"
                         "  Insertion sort  O(n^2):      " + insertionText + "\n" + check
                         + " First 100 books after sorting:");

    // Largest to smallest: flip the sorted array
    if (sortOrder->currentIndex() == 1) {
        reverseOrder(mergeResult);
    }
    showBooks(sortTable, firstN(mergeResult, 100));
}

// ==================== Scale-up test tab ====================

// Runs the scale-up test (same as main.cpp), then shows it as the newest run.
void LibraryWindow::runTest() {
    testMessage->setText("Running... the window will freeze until it finishes (less than a minute).");
    QApplication::processEvents();  // show the message before the test starts
    QApplication::setOverrideCursor(Qt::WaitCursor);
    runScaleTest(idArray, RESULTS_FILE, HISTORY_FILE);
    QApplication::restoreOverrideCursor();
    refreshRuns();  // reload the history so the new run shows up first
}

// Reads results_history.csv and fills the "Show run" list with the last 25 runs, newest first.
void LibraryWindow::refreshRuns() {
    history = loadHistory(HISTORY_FILE);  // from Experiment.h
    std::vector<std::string> runs = lastRuns(history, 25);

    runPicker->clear();
    for (const std::string& run : runs) {
        runPicker->addItem(QString::fromStdString(run));
    }

    if (runs.empty()) {
        testTable->setRowCount(0);
        return;
    }
    testMessage->setText("Latest run: " + QString::fromStdString(runs[0]) + "   ("
                         + QString::number(runs.size()) + " of the last 25 runs saved, pick one above)");
    runPicker->setCurrentIndex(0);
    showRun();
}

// Shows the results of the run picked in the "Show run" list.
void LibraryWindow::showRun() {
    std::string run = runPicker->currentText().toStdString();
    testTable->setRowCount(0);
    for (const ResultRow& result : history) {
        if (result.runTime != run) {
            continue;
        }
        int row = testTable->rowCount();
        testTable->insertRow(row);
        testTable->setItem(row, 0, new QTableWidgetItem(withCommas(result.books)));
        testTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(result.algorithm)));
        testTable->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(result.bigO)));
        testTable->setItem(row, 3, new QTableWidgetItem(timeText(result.microseconds)));
    }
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
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);  // the title column fills the space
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
    table->setUpdatesEnabled(false);  // fill the whole table first, then draw it once (faster)
    table->setRowCount(0);
    for (int id : ids) {
        if (catalog.count(id) == 0) {
            continue;
        }
        int row = table->rowCount();
        table->insertRow(row);
        setRow(table, row, catalog[id]);
    }
    table->setUpdatesEnabled(true);
    if (table->rowCount() == 1) {
        table->selectRow(0);  // one result: select it so the buttons work right away
    }
    if (table == bookTable) {
        updateButtons();
    }
}

// Puts one book in one row. Available shows in green.
// A borrowed book is greyed out: the whole row turns grey.
void LibraryWindow::setRow(QTableWidget* table, int row, const Book& book) {
    table->setItem(row, 0, new QTableWidgetItem(QString::number(book.bookId)));
    table->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(book.title)));
    table->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(book.author)));
    table->setItem(row, 3, new QTableWidgetItem(QString::number(book.year)));
    QTableWidgetItem* status = new QTableWidgetItem("Available");
    status->setForeground(QBrush(QColor(20, 130, 50)));  // green
    table->setItem(row, 4, status);

    if (book.borrowedBy != "") {
        status->setText("Borrowed");
        for (int column = 0; column < 5; column++) {
            table->item(row, column)->setForeground(QBrush(QColor(140, 140, 140)));  // grey text
            table->item(row, column)->setBackground(QBrush(QColor(225, 225, 225)));  // light grey row
        }
    }
}

// Returns the ID of the selected book, or -1 if nothing is selected.
int LibraryWindow::selectedId() {
    if (bookTable->selectedItems().isEmpty()) {
        QMessageBox::information(this, "Library", "Click a book in the list first.");
        return -1;
    }
    int id = bookTable->item(bookTable->currentRow(), 0)->text().toInt();
    return id;
}

// The bar at the bottom of the window: books and how many are borrowed.
void LibraryWindow::updateStatusBar() {
    QString text = withCommas(catalog.size()) + " books   |   " + withCommas(borrowedCount)
                   + " borrowed   |   " + withCommas((long long)catalog.size() - borrowedCount) + " available";
    statusBar()->showMessage(text);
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
