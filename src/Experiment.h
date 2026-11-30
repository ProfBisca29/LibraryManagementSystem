// Experiment.h
// The scale-up test.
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
// Every run is stamped with the date and time it ran, and saved two ways:
//   data/results.csv          just the latest run
//   data/results_history.csv  every run ever, so we can look back at the last 25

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

// How many searches we time at each size. We report the average per search.
// Binary and hash table searches are so fast that we need lots of them,
// so the total time is long enough that a small problem on the computer
// doesn't throw off the result.
const int LINEAR_SEARCHES = 1000;
const int FAST_SEARCHES = 100000;  // for binary search and the hash table

// Insertion sort is O(n^2). Past this size the test would take minutes, so we skip it here.
const int INSERTION_LIMIT = 100000;

// One result: when the test ran, how many books, which algorithm, and how long it took.
struct ResultRow {
    std::string runTime;
    int books = 0;
    std::string algorithm;
    std::string bigO;
    double microseconds = 0;
};

// Prints one result and saves it to both files.
inline void saveResult(std::ofstream& latest, std::ofstream& history, const std::string& runTime,
                       int books, const std::string& algorithm, const std::string& bigO,
                       double microseconds) {
    std::cout << "  " << algorithm << " (" << bigO << "): " << formatTime(microseconds) << std::endl;
    latest << books << "," << algorithm << "," << bigO << "," << microseconds << "\n";
    history << runTime << "," << books << "," << algorithm << "," << bigO << "," << microseconds << "\n";
    latest.flush();  // write it now, so nothing is lost if the test is stopped early
    history.flush();
}

// Times one sort, SORT_RUNS times, each on a fresh unsorted copy. Returns the average.
// sortName says which sort to run. The last sorted copy is saved into sortedResult.
inline double timeSort(const std::string& sortName, const std::vector<int>& unsortedIds,
                       std::vector<int>& sortedResult) {
    double total = 0;
    for (int run = 0; run < SORT_RUNS; run++) {
        std::vector<int> copy = unsortedIds;  // fresh unsorted copy (not timed)
        auto start = std::chrono::steady_clock::now();
        if (sortName == "Insertion sort") {
            insertionSort(copy, 600);  // up to 10 minutes, so it always finishes here
        } else if (sortName == "Merge sort") {
            mergeSort(copy);
        } else if (sortName == "Quick sort") {
            quickSort(copy);
        } else {
            radixSort(copy);
        }
        total += microsecondsSince(start);
        sortedResult = copy;
    }
    double average = total / SORT_RUNS;
    return average;
}

// Runs the whole scale-up test on the book IDs.
// Returns the date and time it ran, like "2026-11-29 16:30:12".
inline std::string runScaleTest(const std::vector<int>& allIds, const std::string& latestPath,
                                const std::string& historyPath) {
    std::string runTime = currentDateTime();
    std::cout << "Scale-up test started " << runTime << std::endl;

    std::ofstream latest(latestPath);
    latest << "Books,Algorithm,BigO,Microseconds\n";

    bool newHistory = !std::ifstream(historyPath).good();  // is this the first run ever?
    std::ofstream history(historyPath, std::ios::app);     // app = add to the end, keep old runs
    if (newHistory) {
        history << "RunTime,Books,Algorithm,BigO,Microseconds\n";
    }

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
            double time = timeSort("Insertion sort", ids, sortedIds);
            saveResult(latest, history, runTime, n, "Insertion sort", "O(n^2)", time);
        } else {
            std::cout << "  Insertion sort (O(n^2)): skipped, too slow at this size" << std::endl;
        }
        double mergeTime = timeSort("Merge sort", ids, sortedIds);
        saveResult(latest, history, runTime, n, "Merge sort", "O(n log n)", mergeTime);
        double quickTime = timeSort("Quick sort", ids, sortedIds);
        saveResult(latest, history, runTime, n, "Quick sort", "O(n log n)", quickTime);
        double radixTime = timeSort("Radix sort", ids, sortedIds);
        saveResult(latest, history, runTime, n, "Radix sort", "O(d*n)", radixTime);

        if (!isSorted(sortedIds)) {
            std::cout << "  WARNING: the sort result is out of order!" << std::endl;
        }

        // ---- SEARCHES ----
        // Linear search targets: IDs spread evenly through the unsorted array, so
        // linear search sometimes finds them early and sometimes late
        // (n/2 steps on average).
        std::vector<int> linearTargets;
        for (int k = 0; k < LINEAR_SEARCHES; k++) {
            linearTargets.push_back(ids[k * (n / LINEAR_SEARCHES)]);
        }
        // Binary and hash table targets: walk through the unsorted array, which is in
        // random order, so we look up random IDs. At small sizes it wraps around.
        std::vector<int> fastTargets;
        for (int k = 0; k < FAST_SEARCHES; k++) {
            fastTargets.push_back(ids[k % n]);
        }

        // Build a hash table of the same IDs (not timed, we only time the searching).
        std::unordered_set<int> hashTable(ids.begin(), ids.end());

        int found = 0;  // we count what we find so the compiler can't skip the searches

        auto start = std::chrono::steady_clock::now();
        for (int target : linearTargets) {
            if (linearSearch(ids, target) != -1) {
                found++;
            }
        }
        saveResult(latest, history, runTime, n, "Linear search", "O(n)",
                   microsecondsSince(start) / LINEAR_SEARCHES);

        start = std::chrono::steady_clock::now();
        for (int target : fastTargets) {
            if (binarySearch(sortedIds, target) != -1) {
                found++;
            }
        }
        saveResult(latest, history, runTime, n, "Binary search", "O(log n)",
                   microsecondsSince(start) / FAST_SEARCHES);

        start = std::chrono::steady_clock::now();
        for (int target : fastTargets) {
            if (hashTable.count(target) > 0) {
                found++;
            }
        }
        saveResult(latest, history, runTime, n, "Hash table search", "O(1)",
                   microsecondsSince(start) / FAST_SEARCHES);

        if (found != LINEAR_SEARCHES + FAST_SEARCHES * 2) {
            std::cout << "  WARNING: some searches missed an ID that is there!" << std::endl;
        }
    }

    std::cout << std::endl << "Saved to " << latestPath << " and " << historyPath << std::endl;
    return runTime;
}

// Reads every result from results_history.csv.
inline std::vector<ResultRow> loadHistory(const std::string& historyPath) {
    std::vector<ResultRow> rows;
    std::ifstream file(historyPath);
    std::string line;
    std::getline(file, line);  // skip the header row
    while (std::getline(file, line)) {
        // split at the commas: RunTime,Books,Algorithm,BigO,Microseconds
        std::vector<std::string> fields;
        std::string current;
        for (char c : line) {
            if (c == ',') {
                fields.push_back(current);
                current = "";
            } else if (c != '\r') {
                current += c;
            }
        }
        fields.push_back(current);
        if (fields.size() != 5) {
            continue;
        }
        ResultRow row;
        row.runTime = fields[0];
        row.books = std::stoi(fields[1]);
        row.algorithm = fields[2];
        row.bigO = fields[3];
        row.microseconds = std::stod(fields[4]);
        rows.push_back(row);
    }
    return rows;
}

// Returns the run times of the last 25 runs, newest first.
inline std::vector<std::string> lastRuns(const std::vector<ResultRow>& rows, int howMany = 25) {
    std::vector<std::string> runs;  // each run time once, oldest first
    for (const ResultRow& row : rows) {
        if (runs.empty() || runs.back() != row.runTime) {
            runs.push_back(row.runTime);
        }
    }
    std::vector<std::string> newestFirst;
    for (int i = (int)runs.size() - 1; i >= 0 && (int)newestFirst.size() < howMany; i--) {
        newestFirst.push_back(runs[i]);
    }
    return newestFirst;
}
