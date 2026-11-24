// Experiment.h
// The scale-up test (menu option 9).
//
// We start small and scale up: run every search and sort on 10,000 books,
// then 50,000, 100,000, 500,000 and 1,000,000, and time each one.
// If the times grow the way the Big-O says they should, our results match
// the theory. For example, when n goes up 10 times:
//   O(1)        stays about the same
//   O(log n)    goes up a tiny bit
//   O(n)        goes up about 10 times
//   O(n log n)  goes up a bit more than 10 times
//   O(n^2)      goes up about 100 times
//
// Every result is also saved to data/results.csv so we can make graphs for the report.

#pragma once

#include <fstream>
#include <iostream>
#include <string>
#include <unordered_set>
#include <vector>

#include "Search.h"
#include "Sort.h"
#include "Timer.h"

// How many times we run each sort. We report the average.
const int SORT_RUNS = 3;

// How many different IDs we search for at each size. We report the average per search.
const int SEARCHES = 100;

// Insertion sort is O(n^2). Past this size it would take minutes to hours, so we skip it.
const int INSERTION_LIMIT = 100000;

// Prints one result on the screen and saves it as one line in the results file.
inline void saveResult(std::ofstream& file, int books, const std::string& algorithm,
                       const std::string& bigO, double microseconds) {
    std::cout << "  " << algorithm << " (" << bigO << "): " << formatTime(microseconds) << std::endl;
    file << books << "," << algorithm << "," << bigO << "," << microseconds << "\n";
    file.flush();  // write it now, so nothing is lost if the test is stopped early
}

// Times one sort, SORT_RUNS times, each on a fresh unsorted copy. Returns the average.
// sortFunction is the sort to run (insertionSort, mergeSort or quickSort).
// The last sorted copy is saved into sortedResult.
inline double timeSort(void (*sortFunction)(std::vector<int>&, bool),
                       const std::vector<int>& unsortedIds, std::vector<int>& sortedResult) {
    double total = 0;
    for (int run = 0; run < SORT_RUNS; run++) {
        std::vector<int> copy = unsortedIds;  // fresh unsorted copy (not timed)
        auto start = std::chrono::steady_clock::now();
        sortFunction(copy, true);
        total += microsecondsSince(start);
        sortedResult = copy;
    }
    double average = total / SORT_RUNS;
    return average;
}

// Runs the whole scale-up test on the book IDs and saves the results to resultsPath.
inline void runScaleTest(const std::vector<int>& allIds, const std::string& resultsPath) {
    std::ofstream file(resultsPath);
    file << "Books,Algorithm,BigO,Microseconds\n";

    std::vector<int> sizes = {10000, 50000, 100000, 500000, 1000000};

    for (int n : sizes) {
        if (n > (int)allIds.size()) {
            break;  // not enough books for this size
        }
        std::cout << std::endl << "----- " << n << " books -----" << std::endl;

        // The first n IDs. They're already in random order because generate_dataset shuffled them.
        std::vector<int> ids(allIds.begin(), allIds.begin() + n);

        // ---- SORTS (average of SORT_RUNS runs each) ----
        std::vector<int> sortedIds;
        if (n <= INSERTION_LIMIT) {
            double time = timeSort(insertionSort, ids, sortedIds);
            saveResult(file, n, "Insertion sort", "O(n^2)", time);
        } else {
            std::cout << "  Insertion sort (O(n^2)): skipped, too slow at this size" << std::endl;
        }
        double mergeTime = timeSort(mergeSort, ids, sortedIds);
        saveResult(file, n, "Merge sort", "O(n log n)", mergeTime);
        double quickTime = timeSort(quickSort, ids, sortedIds);
        saveResult(file, n, "Quick sort", "O(n log n)", quickTime);

        if (!isSorted(sortedIds, true)) {
            std::cout << "  WARNING: the sort result is out of order!" << std::endl;
        }

        // ---- SEARCHES (average of SEARCHES different IDs) ----
        // Pick IDs spread evenly through the unsorted array, so linear search
        // sometimes finds them early and sometimes late (n/2 steps on average).
        std::vector<int> targets;
        for (int k = 0; k < SEARCHES; k++) {
            targets.push_back(ids[k * (n / SEARCHES)]);
        }

        // Build a hash table of the same IDs (not timed, we only time the searching).
        std::unordered_set<int> hashTable(ids.begin(), ids.end());

        int found = 0;  // we count what we find so the compiler can't skip the searches

        auto start = std::chrono::steady_clock::now();
        for (int target : targets) {
            if (linearSearch(ids, target) != -1) {
                found++;
            }
        }
        saveResult(file, n, "Linear search", "O(n)", microsecondsSince(start) / SEARCHES);

        start = std::chrono::steady_clock::now();
        for (int target : targets) {
            if (binarySearch(sortedIds, target) != -1) {
                found++;
            }
        }
        saveResult(file, n, "Binary search", "O(log n)", microsecondsSince(start) / SEARCHES);

        start = std::chrono::steady_clock::now();
        for (int target : targets) {
            if (hashTable.count(target) > 0) {
                found++;
            }
        }
        saveResult(file, n, "Hash table search", "O(1)", microsecondsSince(start) / SEARCHES);

        if (found != SEARCHES * 3) {
            std::cout << "  WARNING: some searches missed an ID that is there!" << std::endl;
        }
    }

    std::cout << std::endl << "Saved all results to " << resultsPath << std::endl;
}
