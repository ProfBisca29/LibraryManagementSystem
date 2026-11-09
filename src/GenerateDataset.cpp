// GenerateDataset.cpp
// Makes our million-record dataset from the Kaggle data.
//
// Kaggle gives us 271,360 real books. Real libraries own several copies of a
// book, so we make 4 copies of each one and give every copy its own ID.
// 271,357 good books x 4 copies = 1,085,428 records.
//
// DATA STRUCTURE: std::vector<Book> (a dynamic array)
//
// Steps:
//   1. Read the real books from data/Books.csv
//   2. Make 4 copies of each book and number them 1 to n
//   3. Shuffle them into random order (fixed seed, so everyone gets the same file)
//   4. Save them to data/library_1M.csv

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

    // STEP 1: read the real books from Kaggle into a vector
    int skipped = 0;
    vector<Book> kaggleBooks = loadKaggleBooks(string(DATA_DIR) + "/Books.csv", skipped);
    if (kaggleBooks.size() == 0) {
        cout << "Couldn't read data/Books.csv. Download it from Kaggle and put it in the data folder." << endl;
        return 1;
    }
    cout << "Read " << kaggleBooks.size() << " books from Kaggle ("
         << skipped << " broken rows skipped)" << endl;

    // STEP 2: make 4 copies of every book and give each copy an ID from 1 to n.
    // Every copy gets added once, so this is O(n).
    vector<Book> library;
    int nextId = 1;
    for (Book book : kaggleBooks) {
        for (int copy = 1; copy <= 4; copy++) {
            book.copyId = nextId;
            nextId++;
            library.push_back(book);  // add to the end of the vector: O(1)
        }
    }

    // STEP 3: shuffle the copies into random order, O(n).
    // The fixed seed (42) means everyone on the team gets the exact same order.
    // This way the data starts out unsorted, which is what we need to test sorting.
    mt19937 randomGenerator(42);
    shuffle(library.begin(), library.end(), randomGenerator);

    // STEP 4: save everything to data/library_1M.csv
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
