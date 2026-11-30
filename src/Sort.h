// Sort.h
// The four sorting algorithms. Each one sorts an array of book IDs
// from smallest to largest.
//
//   Insertion sort  -> O(n^2)       simple, but way too slow for a million books
//   Merge sort      -> O(n log n)   splits in half and merges back
//   Quick sort      -> O(n log n)   on average, picks a pivot and splits around it
//   Radix sort      -> O(d * n)     sorts digit by digit with buckets, no comparing
//
// To sort largest to smallest, we sort smallest to largest and then
// flip the array with reverseOrder.

#pragma once

#include <chrono>
#include <vector>

// Returns true if the array is in order, smallest to largest. We use it to check our sorts.
inline bool isSorted(const std::vector<int>& ids) {
    for (int i = 1; i < (int)ids.size(); i++) {
        if (ids[i - 1] > ids[i]) {
            return false;
        }
    }
    return true;
}

// Flips the array so it goes largest to smallest. Swaps from both ends: O(n).
inline void reverseOrder(std::vector<int>& ids) {
    int left = 0;
    int right = (int)ids.size() - 1;
    while (left < right) {
        int temp = ids[left];
        ids[left] = ids[right];
        ids[right] = temp;
        left++;
        right--;
    }
}

// ---------- INSERTION SORT: O(n^2) ----------
// Like sorting cards in your hand. Take the next card and slide it left
// until it's in the right spot. In the worst case every card slides past
// every other card, so it's O(n^2).
// It gives up after maxSeconds, so we can see how far it gets in 10 seconds.
// Returns how many values got sorted (all of them if it finished in time).
inline int insertionSort(std::vector<int>& ids, double maxSeconds) {
    auto start = std::chrono::steady_clock::now();
    for (int i = 1; i < (int)ids.size(); i++) {
        // check the clock every 1,000 values (checking every time would slow it down)
        if (i % 1000 == 0) {
            double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
            if (seconds > maxSeconds) {
                return i;  // out of time, only the first i values are sorted
            }
        }
        int current = ids[i];
        int j = i - 1;
        while (j >= 0 && ids[j] > current) {
            ids[j + 1] = ids[j];  // shift bigger values one spot right
            j--;
        }
        ids[j + 1] = current;  // drop it into the gap
    }
    return (int)ids.size();
}

// ---------- MERGE SORT: O(n log n) ----------
// Split the array in half, sort each half, then merge the two sorted halves.
// Splitting in half over and over takes log n levels, and merging each
// level touches all n IDs, so it's O(n log n).

// Merges two sorted pieces, ids[left..middle] and ids[middle+1..right],
// into one sorted piece. temp is extra space to merge into.
inline void mergeHalves(std::vector<int>& ids, std::vector<int>& temp,
                        int left, int middle, int right) {
    int i = left;        // next spot in the left half
    int j = middle + 1;  // next spot in the right half
    int k = left;        // next spot in temp

    // take whichever front value is smaller
    while (i <= middle && j <= right) {
        if (ids[i] <= ids[j]) {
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
inline void mergeSortPart(std::vector<int>& ids, std::vector<int>& temp, int left, int right) {
    if (left >= right) {
        return;  // 0 or 1 values, already sorted
    }
    int middle = left + (right - left) / 2;
    mergeSortPart(ids, temp, left, middle);       // sort the left half
    mergeSortPart(ids, temp, middle + 1, right);  // sort the right half
    mergeHalves(ids, temp, left, middle, right);  // merge them
}

inline void mergeSort(std::vector<int>& ids) {
    std::vector<int> temp(ids.size());  // made once and reused
    mergeSortPart(ids, temp, 0, (int)ids.size() - 1);
}

// ---------- QUICK SORT: O(n log n) average, O(n^2) worst ----------
// Pick a pivot value. Move everything smaller to its left and everything
// bigger to its right. Now the pivot is in its final spot.
// Do the same to the left side and the right side.
//
// We use the MIDDLE value as the pivot. If we used the last value and the
// array was already sorted, every split would be lopsided and it would
// slow down to O(n^2).

// Puts the pivot in its final spot and returns where that is.
inline int partitionAroundPivot(std::vector<int>& ids, int low, int high) {
    int middle = low + (high - low) / 2;
    int temp = ids[middle];  // move the middle value to the end to use as the pivot
    ids[middle] = ids[high];
    ids[high] = temp;
    int pivot = ids[high];

    int i = low;  // everything before i is smaller than the pivot
    for (int j = low; j < high; j++) {
        if (ids[j] <= pivot) {
            temp = ids[i];  // swap ids[i] and ids[j]
            ids[i] = ids[j];
            ids[j] = temp;
            i++;
        }
    }
    temp = ids[i];  // put the pivot right after the smaller side
    ids[i] = ids[high];
    ids[high] = temp;
    return i;
}

// Sorts ids[low..high] with quick sort.
inline void quickSortPart(std::vector<int>& ids, int low, int high) {
    if (low >= high) {
        return;  // 0 or 1 values, already sorted
    }
    int pivotSpot = partitionAroundPivot(ids, low, high);
    quickSortPart(ids, low, pivotSpot - 1);   // sort the left side
    quickSortPart(ids, pivotSpot + 1, high);  // sort the right side
}

inline void quickSort(std::vector<int>& ids) {
    quickSortPart(ids, 0, (int)ids.size() - 1);
}

// ---------- RADIX SORT: O(d * n) ----------
// d = how many digits the biggest ID has (7 for our IDs), so it's about 7 passes over n.
// It never compares two IDs. It puts every ID in one of 10 buckets (0 to 9) by its
// last digit, then by its tens digit, then hundreds, and so on. Each pass keeps the
// order from the pass before, so after the biggest digit the whole array is sorted.
inline void radixSort(std::vector<int>& ids) {
    int biggest = 0;
    for (int id : ids) {
        if (id > biggest) {
            biggest = id;
        }
    }
    for (int place = 1; biggest / place > 0; place = place * 10) {  // 1, 10, 100, ...
        std::vector<std::vector<int>> buckets(10);  // one bucket for each digit 0 to 9
        for (int id : ids) {
            int digit = (id / place) % 10;
            buckets[digit].push_back(id);
        }
        ids.clear();
        for (int d = 0; d < 10; d++) {  // empty the buckets back in order 0 to 9
            for (int id : buckets[d]) {
                ids.push_back(id);
            }
        }
    }
}
