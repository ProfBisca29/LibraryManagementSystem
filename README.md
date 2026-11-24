# Library Management System (CSCI 377)

Sarem Mahmood, Sergio Alegre, Andrew

A library management system in C++ that compares how different data structures
and algorithms handle adding, deleting, searching and sorting on over a million
real book records, and checks the measured times against their time complexities.

## What's in here

| File | What it does |
|---|---|
| `src/Book.h` | The `Book` struct. One record is one real Goodreads book, with its real Goodreads ID |
| `src/User.h` | The `User` struct. A library member who can borrow books |
| `src/Dataset.h` | Reads the Goodreads JSON file and reads/writes our library file, using a **vector** (dynamic array) |
| `src/Search.h` | **Linear search** and **binary search**, plus insert/delete in a sorted array |
| `src/Sort.h` | **Insertion sort**, **merge sort** and **quick sort**, smallest-to-largest or largest-to-smallest |
| `src/Timer.h` | Timing helpers (`std::chrono::steady_clock`) |
| `src/Experiment.h` | The scale-up test (menu option 7). Times every search and sort at 10k, 50k, 100k, 500k and 1M books and saves `data/results.csv` |
| `src/GenerateDataset.cpp` | **Program 1** (run once). Reads the 1.1 million Goodreads books, shuffles them with a fixed seed, and saves `data/library_1M.csv` |
| `src/main.cpp` | **Program 2.** The menu. Loads `library_1M.csv` on startup into a hash table, an unsorted array and a sorted array |
| `src/LibraryWindow.cpp` | **Program 3.** The same library in a window (Qt Widgets): tabs for Books, Sort, Users and the scale-up test, with buttons instead of typing numbers. Uses the same search, sort and timing code |
| `CMakeLists.txt` | Build setup for all three programs. Works in Qt Creator on Windows and Mac. The window program only builds when Qt is installed |

## The menu

| Option | What it does | Algorithms / Big-O |
|---|---|---|
| 1. Search books | By book ID: searches 3 ways and shows the average time of each. By title: finds books with that text in the title | Linear search O(n), binary search O(log n), hash table O(1). Title: linear search O(n) |
| 2. Sort books | Asks what to sort (book ID smallest to largest, or largest to smallest) and how many, then sorts 3 ways and checks the order | Insertion sort O(n²), merge sort O(n log n), quick sort O(n log n) |
| 3. Borrow or return a book | Checks a book out to a user, or back in | Hash table O(1) |
| 4. Manage books | Add, edit or remove a book. Add and remove update all 3 structures and time each one | Add: hash table O(1), unsorted array O(1), sorted array O(n). Remove: hash table O(1), unsorted array O(n), sorted array O(n) |
| 5. Manage users | Add, edit, remove and list users | Hash table O(1) |
| 6. Library stats | Books, checked out, available, users, array sizes | O(n) |
| 7. Scale-up timing test | Starts at 10,000 books and scales up to 1,000,000, saves `data/results.csv` for graphs | All of the above |

Insertion sort only runs on 100,000 books or fewer, because O(n²) on a million books would take hours.

## Results

Measured on Sarem's MacBook Pro, Release build, on the real Goodreads books (menu option 7).
Each sort is the average of 3 runs. Linear search is the average of 1,000 searches.
Binary search and the hash table are the average of 100,000 searches.

| Books | Insertion sort | Merge sort | Quick sort | Linear search | Binary search | Hash table |
|---|---|---|---|---|---|---|
| 10,000 | 18.6 ms | 0.72 ms | 0.67 ms | 2.31 µs | 0.040 µs | 0.008 µs |
| 50,000 | 211 ms | 2.64 ms | 2.75 ms | 7.90 µs | 0.040 µs | 0.010 µs |
| 100,000 | 834 ms | 6.15 ms | 6.46 ms | 18.5 µs | 0.050 µs | 0.022 µs |
| 500,000 | skipped | 33.5 ms | 35.4 ms | 82.8 µs | 0.060 µs | 0.018 µs |
| 1,000,000 | skipped | 73.4 ms | 71.7 ms | 162 µs | 0.070 µs | 0.022 µs |

What this shows:

- **Insertion sort, O(n²):** twice the books (50k to 100k) took about 4 times as long (211 ms to 834 ms).
  The 10,000 result is a bit high because it's the very first thing the test times, while the computer is still warming up.
- **Merge sort and quick sort, O(n log n):** 10 times the books (100k to 1M) took about 11 to 12 times as long. O(n log n) predicts about 12.
- **Linear search, O(n):** 10 times the books took about 9 times as long (18.5 µs to 162 µs), and 500k to 1M almost exactly doubled.
- **Binary search, O(log n):** 100 times the books only went from 0.04 µs to 0.07 µs.
- **Hash table, O(1):** stayed flat at about 0.01 to 0.02 µs no matter how many books.

Times change from computer to computer, but the pattern stays the same.

## Dataset

We use the **Large books metadata dataset (~50 million entries)** from Kaggle:
https://www.kaggle.com/datasets/opalskies/large-books-metadata-dataset-50-mill-entries

Its `books.json` has about 50 million real Goodreads books, one per line in JSON
(85 GB unzipped). We only need a million, so we pull out the first 1.1 million
lines without unzipping the whole thing. No books are copied or made up.

`generate_dataset` only needs to run **once**. After that, `library` loads
`data/library_1M.csv` every time it starts.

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
     (change the zip name to match yours). Then run `generate_dataset` once. Don't double-click the zip, it would try to unzip all 90 GB.

## Run it

1. In Qt Creator: **File > Open File or Project**, pick `CMakeLists.txt`.
2. For timing, switch to **Release** (computer icon at the bottom left > Release). Debug works but runs much slower.
3. Build with Cmd+B (Ctrl+B on Windows).
4. In Qt Creator's **Terminal** tab, run one of these (the folder name depends on your kit and whether it's Debug or Release):
   - the **window** version:
     ```
     ./build/Qt_6_12_0_for_macOS_Release/library_gui
     ```
   - the **command line** menu (the Application Output panel can't take typing, so use the Terminal tab):
     ```
     ./build/Qt_6_12_0_for_macOS_Release/library
     ```

## Data files and GitHub

`books_1M.json` (about 2 GB), `library_1M.csv` (about 60 to 100 MB) and `results.csv`
stay off GitHub. Share `library_1M.csv` with Google Drive instead.

## Next tasks

| Task | Who |
|---|---|
| Dataset, generator, menu, users, timing and scale-up test | Done |
| Search: linear, binary, hash table | Done |
| Sort: insertion, merge, quick, both directions | Done |
| Graphs from `results.csv` (time vs n, compared to O(1), O(log n), O(n), O(n log n), O(n²)) | Everyone |
| Report: every section filled in with implementation details | Everyone |
| Extra if time: radix sort, interpolation search, sort by title | Andrew / Sergio |
| Qt window UI (`library_gui`) | Done |
| Slides and final demo | Everyone |

Starter code was drafted with help from Claude (AI) and reviewed by the team.
