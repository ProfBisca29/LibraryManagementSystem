// Sort.h
// The three sorting algorithms. Each one sorts an array of book IDs.
//
//   Insertion sort  -> O(n^2)       simple, but way too slow for a million books
//   Merge sort      -> O(n log n)   always, splits in half and merges back
//   Quick sort      -> O(n log n)   on average, picks a pivot and splits around it
//
// Every sort takes an "ascending" flag:
//   true  = smallest to largest  (1, 2, 3, ...)
//   false = largest to smallest  (... 3, 2, 1)

#pragma once

#include <utility>
#include <vector>

// Returns true if a is allowed to come before b in the order we want.
// Smallest to largest: a <= b.  Largest to smallest: a >= b.
inline bool comesFirst(int a, int b, bool ascending) {
    bool result = false;
    if (ascending) {
        result = a <= b;
    } else {
        result = a >= b;
    }
    return result;
}

// Returns true if the array is in the right order. We use it to check our sorts.
inline bool isSorted(const std::vector<int>& ids, bool ascending) {
    for (int i = 1; i < (int)ids.size(); i++) {
        if (!comesFirst(ids[i - 1], ids[i], ascending)) {
            return false;
        }
    }
    return true;
}

// ---------- INSERTION SORT: O(n^2) ----------
// Like sorting cards in your hand. Take the next card and slide it left
// until it's in the right spot. In the worst case every card slides past
// every other card, so it's O(n^2).
inline void insertionSort(std::vector<int>& ids, bool ascending) {
    for (int i = 1; i < (int)ids.size(); i++) {
        int current = ids[i];
        int j = i - 1;
        // shift bigger (or smaller) values one spot right to open a gap
        while (j >= 0 && !comesFirst(ids[j], current, ascending)) {
            ids[j + 1] = ids[j];
            j--;
        }
        ids[j + 1] = current;  // drop it into the gap
    }
}

// ---------- MERGE SORT: O(n log n) ----------
// Split the array in half, sort each half, then merge the two sorted halves.
// Splitting in half over and over takes log n levels, and merging each
// level touches all n IDs, so it's O(n log n).

// Merges two sorted pieces, ids[left..middle] and ids[middle+1..right],
// into one sorted piece. temp is extra space to merge into.
inline void mergeHalves(std::vector<int>& ids, std::vector<int>& temp,
                        int left, int middle, int right, bool ascending) {
    int i = left;        // next spot in the left half
    int j = middle + 1;  // next spot in the right half
    int k = left;        // next spot in temp

    // take whichever front value should come first
    while (i <= middle && j <= right) {
        if (comesFirst(ids[i], ids[j], ascending)) {
            temp[k] = ids[i];
            i++;
        } else {
            temp[k] = ids[j];
            j++;
        }
        k++;
    }
    // copy whatever is left over
    while (i <= middle) {
        temp[k] = ids[i];
        i++;
        k++;
    }
    while (j <= right) {
        temp[k] = ids[j];
        j++;
        k++;
    }
    // copy the merged piece back
    for (int m = left; m <= right; m++) {
        ids[m] = temp[m];
    }
}

// Sorts ids[left..right] with merge sort.
inline void mergeSortPart(std::vector<int>& ids, std::vector<int>& temp,
                          int left, int right, bool ascending) {
    if (left >= right) {
        return;  // 0 or 1 values, already sorted
    }
    int middle = left + (right - left) / 2;
    mergeSortPart(ids, temp, left, middle, ascending);       // sort the left half
    mergeSortPart(ids, temp, middle + 1, right, ascending);  // sort the right half
    mergeHalves(ids, temp, left, middle, right, ascending);  // merge them
}

inline void mergeSort(std::vector<int>& ids, bool ascending) {
    std::vector<int> temp(ids.size());  // made once and reused, so we don't keep making new ones
    mergeSortPart(ids, temp, 0, (int)ids.size() - 1, ascending);
}

// ---------- QUICK SORT: O(n log n) average, O(n^2) worst ----------
// Pick a pivot value. Move everything that comes before it to the left and
// everything after it to the right. Now the pivot is in its final spot.
// Do the same to the left side and the right side.
//
// We use the MIDDLE value as the pivot. If we used the last value and the
// array was already sorted, every split would be lopsided and it would
// slow down to O(n^2).

// Puts the pivot in its final spot and returns where that is.
inline int partitionAroundPivot(std::vector<int>& ids, int low, int high, bool ascending) {
    int middle = low + (high - low) / 2;
    std::swap(ids[middle], ids[high]);  // move the middle value to the end to use as pivot
    int pivot = ids[high];

    int i = low;  // everything before i comes before the pivot
    for (int j = low; j < high; j++) {
        if (comesFirst(ids[j], pivot, ascending)) {
            std::swap(ids[i], ids[j]);
            i++;
        }
    }
    std::swap(ids[i], ids[high]);  // put the pivot right after the smaller side
    return i;
}

// Sorts ids[low..high] with quick sort.
inline void quickSortPart(std::vector<int>& ids, int low, int high, bool ascending) {
    if (low >= high) {
        return;  // 0 or 1 values, already sorted
    }
    int pivotSpot = partitionAroundPivot(ids, low, high, ascending);
    quickSortPart(ids, low, pivotSpot - 1, ascending);   // sort the left side
    quickSortPart(ids, pivotSpot + 1, high, ascending);  // sort the right side
}

inline void quickSort(std::vector<int>& ids, bool ascending) {
    quickSortPart(ids, 0, (int)ids.size() - 1, ascending);
}
