# Library Management System (CSCI 377)

Sarem Mahmood, Sergio Alegre, Andrew

A library management system in C++ that compares how different data structures
and algorithms handle adding, deleting, searching and sorting on over a million
book records, and checks the measured times against their time complexities.

## What's in here

| File | What it does |
|---|---|
| `src/Book.h` | The `Book` struct. One record is one physical copy of a book, with its own copy ID |
| `src/Dataset.h` | Reads and writes the CSV files using a **vector** (dynamic array). Loads Kaggle's `Books.csv` and saves/loads our `library_1M.csv` |
| `src/GenerateDataset.cpp` | **Program 1.** Makes 4 copies of every Kaggle book, numbers them, shuffles them with a fixed seed, and saves `data/library_1M.csv` |
| `src/main.cpp` | **Program 2.** Command line menu. Loads the million records into a **hash table** (`unordered_map`) and lets you search, borrow, return, add and remove, showing how long each action took |

## Data structures and algorithms so far

| Where | Data structure | Operation | Time complexity |
|---|---|---|---|
| Generator | vector (dynamic array) | add to the end (`push_back`) | O(1) |
| Generator | vector | shuffle all copies | O(n) |
| Menu | hash table (`unordered_map`) | search, insert, delete by copy ID | O(1) average |
| Menu | hash table | search by title (linear search) | O(n) |
| `CMakeLists.txt` | Build setup for both programs. Works in Qt Creator on Windows and Mac |

## Dataset

We use the **Book Recommendation Dataset** (Book-Crossing) from Kaggle:
https://www.kaggle.com/datasets/arashnic/book-recommendation-dataset

It has 271,360 real books (ISBN, title, author, year, publisher). Real libraries
own several copies of a book and each copy has its own barcode, so we make
4 copies of each book. That gives a little over **1,085,000 records**.

A few rows in the Kaggle file are broken (for example, a publisher name sitting in
the year column), so the loader skips those and prints how many it skipped.

## Setup (one time, everyone)

1. Install **Qt Creator** with the Qt Online Installer (free Qt account).
   On Mac, install Xcode from the App Store first. On Windows, check the MinGW compiler box.
2. Clone this repo with GitHub Desktop.
3. Download the Kaggle dataset, unzip it, and put **Books.csv** in the `data` folder.

## Run it

1. In Qt Creator: **File > Open File or Project**, pick `CMakeLists.txt`.
2. Bottom left, set the build to **Release** (much faster than Debug for a million records).
3. Pick **generate_dataset** as the run target and click Run. It makes `data/library_1M.csv`.
   You only need to do this once.
4. Pick **library** as the run target and click Run to use the menu.

If you can't type into the menu in Qt Creator's output panel, go to
**Projects > Run** and check **Run in terminal**.

Command line instead of Qt Creator:

```
cmake -S . -B build
cmake --build build
./build/generate_dataset
./build/library
```

## Data files and GitHub

`Books.csv` and `library_1M.csv` are both over 50 MB, so they're in `.gitignore`
and never get pushed. Everyone runs `generate_dataset` on their own computer, and
because the shuffle uses a fixed seed (42), everyone gets the exact same file.

## Next tasks

| Task | Who |
|---|---|
| Dataset loader, million-record generator, first menu | Sarem (done) |
| Unsorted array, sorted array and hash table classes with insert, delete and search | Sergio |
| Linear search, binary search, interpolation search (We will have to see how to implement, this is a maybe) | Sarem |
| Insertion sort, merge sort | Sarem & Sergio |
| Quick sort, radix sort | Andrew |
| Timing code (`std::chrono`), runs at 10k / 100k / 500k / 1M, results CSV | Sarem |
| Qt window UI (This may take a longer time than we think so far at how QT is difficult to navigate | Everyone |
| Experiments, graphs, report, slides | Everyone |
