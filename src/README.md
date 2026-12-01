# Library Management System (CSCI 377)

Sarem Mahmood, Sergio Alegre, Andrew

A library management system in C++ that compares how different data structures
and algorithms handle adding, deleting, searching and sorting on over a million
real book records, and checks the measured times against their time complexities.

## What's in here

| File | What it does |
|---|---|
| `src/Book.h` | The `Book` struct. One record is one real Goodreads book, with its real Goodreads ID |
| `src/Dataset.h` | Reads the Goodreads JSON file, reads and writes our library file (tab-separated), and saves changes back to it |
| `src/Search.h` | Linear search, binary search, finding every ID that starts with some digits, and insert/delete in a sorted array |
| `src/Sort.h` | Insertion sort (with a 10 second limit), merge sort, quick sort and radix sort. Largest-to-smallest just flips the sorted array |
| `src/Timer.h` | Timing helpers (`std::chrono::steady_clock`) and the date and time for each test |
| `src/Experiment.h` | The scale-up test. Times every search and sort at 10k to 1M books, stamps each run with the date and time, and keeps a history |
| `src/GenerateDataset.cpp` | **Program 1** (run once). Turns the Kaggle file into `data/library_1M.csv` |
| `src/LibraryWindow.cpp` | **Program 2, the main one.** The window (front end) made with Qt Widgets |
| `src/main.cpp` | **Program 3 (backup).** The same library as a command line menu |
| `CMakeLists.txt` | Builds all three programs in Qt Creator on Windows or Mac. The window only builds when Qt is installed |

## Data structures

| Name | Structure | Holds |
|---|---|---|
| `catalog` | Hash table (`unordered_map<int, Book>`) | Every full book, key = book ID |
| `idArray` | Unsorted array (`vector<int>`) | Book IDs in the file's order |
| `sortedIds` | Sorted array (`vector<int>`) | Book IDs smallest to largest, built with our merge sort |

## The window (library_gui)

| Tab | What it does | Algorithms / Big-O |
|---|---|---|
| Books | Search by ID 3 ways and compare the times | Linear O(n), binary O(log n), hash table O(1) |
| Books | Every ID that starts with the digits you type, like 87. The list updates on every key press, including backspace | Checks the first digits of every ID in the sorted array, O(n) |
| Books | Search by title | Linear search O(n) |
| Books | Add, edit, remove, borrow, return. Every change is saved to `library_1M.csv`. Borrow only works on available books and Return only on borrowed ones. Borrowed books are greyed out | Add: hash O(1), unsorted O(1), sorted O(n). Remove: hash O(1), both arrays O(n) |
| Sort | Sort by book ID, either direction, 4 ways | Insertion O(n²) (stops at 10 seconds), merge and quick O(n log n), radix O(d·n) |
| Scale-up test | Times everything from 10,000 to 1,000,000 books, stamped with the date and time. Pick any of the last 25 runs | All of the above |

The command line menu has the same features: 1 search, 2 sort, 3 borrow or return, 4 manage books, 5 stats, 6 scale-up test.

## Results (Sarem's MacBook, Release build, real books)

| Books | Insertion sort | Merge sort | Quick sort | Linear search | Binary search | Hash table |
|---|---|---|---|---|---|---|
| 10,000 | 18.6 ms | 0.72 ms | 0.67 ms | 2.31 µs | 0.040 µs | 0.008 µs |
| 50,000 | 211 ms | 2.64 ms | 2.75 ms | 7.90 µs | 0.040 µs | 0.010 µs |
| 100,000 | 834 ms | 6.15 ms | 6.46 ms | 18.5 µs | 0.050 µs | 0.022 µs |
| 500,000 | skipped | 33.5 ms | 35.4 ms | 82.8 µs | 0.060 µs | 0.018 µs |
| 1,000,000 | skipped | 73.4 ms | 71.7 ms | 162 µs | 0.070 µs | 0.022 µs |

Twice the books made insertion sort about 4 times slower (O(n²)). Ten times the books made
merge and quick sort about 12 times slower (O(n log n)) and linear search about 9 times
slower (O(n)). Binary search barely moved (O(log n)) and the hash table stayed flat (O(1)).

## Dataset

**Large books metadata dataset (~50 million entries)** from Kaggle (Goodreads):
https://www.kaggle.com/datasets/opalskies/large-books-metadata-dataset-50-mill-entries

Its `books.json` is 85 GB unzipped, so we pull out only the first 1.1 million lines:

```
unzip -p ~/Downloads/"archive (1).zip" books.json/books.json | head -n 1100000 > data/books_1M.json
```

Then `generate_dataset` runs **once** to make `data/library_1M.csv`. After that the programs
load the csv every time they start, and save changes back to it. The first time a program runs
it also makes `data/library_1M_backup.csv`. To go back to the original books, copy the backup
over `library_1M.csv`.

## Run it

1. In Qt Creator, open `CMakeLists.txt`. Pick **Release** at the bottom left and click the hammer.
2. In Qt Creator's **Terminal** tab:
   ```
   ./build/Qt_6_12_0_for_macOS_Release/library_gui   # the window
   ./build/Qt_6_12_0_for_macOS_Release/library       # the command line menu
   ```

The data files (`books_1M.json`, `library_1M.csv`, the backup and the results files) stay off GitHub.
Share `library_1M.csv` with Google Drive.

Starter code was drafted with help from Claude (AI) and reviewed by the team.
