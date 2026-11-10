# Library Management System (CSCI 377)

Sarem Mahmood, Sergio Alegre, Andrew

A library management system in C++ that compares how different data structures
and algorithms handle adding, deleting, searching and sorting on over a million
real book records, and checks the measured times against their time complexities.

## What's in here

| File | What it does |
|---|---|
| `src/Book.h` | The `Book` struct. One record is one real Goodreads book, with its real Goodreads ID |
| `src/Dataset.h` | Reads the Goodreads JSON file and reads/writes our CSV file, using a **vector** (dynamic array) |
| `src/GenerateDataset.cpp` | **Program 1.** Reads the 1.1 million Goodreads books, shuffles them with a fixed seed, and saves `data/library_1M.csv` |
| `src/main.cpp` | **Program 2.** Command line menu. Loads the million books into a **hash table** (`unordered_map`) and lets you search, borrow, return, add and remove, showing how long each action took |
| `CMakeLists.txt` | Build setup for both programs. Works in Qt Creator on Windows and Mac |

## Data structures and algorithms so far

| Where | Data structure | Operation | Time complexity |
|---|---|---|---|
| Generator | vector (dynamic array) | add to the end (`push_back`) | O(1) amortized |
| Generator | vector | shuffle all books | O(n) |
| Menu | hash table (`unordered_map`) | search, insert, delete by book ID | O(1) average |
| Menu | hash table | search by title (linear search) | O(n) |

## Dataset

We use the **Large books metadata dataset (~50 million entries)** from Kaggle:
https://www.kaggle.com/datasets/opalskies/large-books-metadata-dataset-50-mill-entries

Its `books.json` has about 50 million real Goodreads books, one per line in JSON
(85 GB unzipped). We only need a million, so we pull out the first 1,100,000 lines
without unzipping the whole thing. All 1,100,000 books are real and each has its
own unique Goodreads ID. No books are copied or made up.

## Results so far (Mac, Debug build)

| What | Time |
|---|---|
| Generator: read, shuffle and save 1,100,000 books | about 12 seconds |
| Menu: load 1,100,000 books into the hash table | about 4 seconds |
| Search by ID (hash table, O(1)) | a few microseconds |
| Search by title (linear search, O(n)) | about 650 milliseconds |

## Setup (one time)

1. Install **Qt Creator** with the Qt Online Installer (free Qt account).
   On Mac, install the command line tools (`xcode-select --install`). On Windows, check the MinGW compiler box.
2. Download this repo (green **Code** button > **Download ZIP**) and unzip it.
3. Make a folder called `data` inside the project folder if it isn't there.
4. Get the data, one of two ways:
   - **Easy way:** get `library_1M.csv` from Sarem's Google Drive link and put it in `data`. Then skip straight to running `library`.
   - **Full way:** download the Kaggle zip (19 GB), then in Terminal run:
     ```
     unzip -p ~/Downloads/"archive (1).zip" books.json/books.json | head -n 1100000 > data/books_1M.json
     ```
     (change the zip name to match yours). Then run `generate_dataset`. Don't double-click the zip, it would try to unzip all 90 GB.

## Run it

1. In Qt Creator: **File > Open File or Project**, pick `CMakeLists.txt`. Build with Cmd+B (Ctrl+B on Windows).
2. Run **generate_dataset** once. It makes `data/library_1M.csv`.
3. Run the menu in Qt Creator's **Terminal** tab (the Application Output panel can't take typing):

./build/Qt_6_12_0_for_macOS_Debug/library

   (the build folder name depends on your kit).

## Data files and GitHub

`books_1M.json` (about 2.2 GB) and `library_1M.csv` are too big for GitHub,
so they stay off it. Share `library_1M.csv` with Google Drive instead.

## Next tasks

| Task | Who |
|---|---|
| Dataset, generator, first menu | Sarem (done) |
| Unsorted array, sorted array and hash table classes with insert, delete and search | Sergio |
| Linear search, binary search, interpolation search (maybe we will have to see how hard the implementation is) | Sergio & Sarem |
| Insertion sort, merge sort | Andrew |
| Quick sort, radix sort | Sarem & Andrew |
| Timing code (`std::chrono`), runs at 10k / 100k / 500k / 1M, results CSV | Sarem |
| Qt window UI | Sarem |
| Experiments, graphs, report | Everyone |
