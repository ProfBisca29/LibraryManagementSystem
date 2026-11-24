// GenerateDataset.cpp
// Makes our million-record dataset from the Kaggle Goodreads data.
//
// The Kaggle "Large books metadata dataset" has about 50 million real Goodreads
// books. We pulled the first 1.1 million lines into data/books_1M.json.
// A few have no title and get skipped, so we end up with just over 1 million
// real books, each with its own real Goodreads ID.
//
// DATA STRUCTURE: std::vector<Book> (a dynamic array)
//
// Steps:
//   1. Read the real books from data/books_1M.json
//   2. Shuffle them into random order (fixed seed, so we get the same file every run)
//   3. Save them to data/library_1M.csv

#include <algorithm>  // shuffle
#include <chrono>     // timing
#include <iostream>
#include <random>     // mt19937 random number generator
#include <string>
#include <vector>

#include "Book.h"
#include "Dataset.h"

using namespace std;

int main() {
    // TIMING: start the clock
    auto start = chrono::steady_clock::now();

    // STEP 1: read the real Goodreads books into a vector.
    // Every line gets read once, so this is O(n).
    int skipped = 0;
    vector<Book> library = loadGoodreadsBooks(string(DATA_DIR) + "/books_1M.json", skipped);
    if (library.size() == 0) {
        cout << "Couldn't read data/books_1M.json. Pull it out of the Kaggle zip first (see README)." << endl;
        return 1;
    }
    cout << "Read " << library.size() << " books from Goodreads ("
         << skipped << " skipped for having no ID or title)" << endl;

    // STEP 2: shuffle the books into random order, O(n).
    // The Kaggle file is already in order by ID, which would make our sorting
    // tests meaningless, so we mix it up first.
    // The fixed seed (42) means we get the exact same order every run.
    mt19937 randomGenerator(42);
    shuffle(library.begin(), library.end(), randomGenerator);

    // STEP 3: save everything to data/library_1M.csv, O(n)
    saveLibrary(string(DATA_DIR) + "/library_1M.csv", library);

    // TIMING: stop the clock and print how long it all took
    auto end = chrono::steady_clock::now();
    double seconds = chrono::duration<double>(end - start).count();

    cout << "Saved " << library.size() << " records to data/library_1M.csv in "
         << seconds << " seconds" << endl;
    cout << endl << "First 5 records:" << endl;
    for (int i = 0; i < 5; i++) {
        cout << "  " << library[i].toString() << endl;
    }
    return 0;
}
