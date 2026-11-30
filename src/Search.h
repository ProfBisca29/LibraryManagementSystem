// Search.h
// The search algorithms, plus adding and removing in a sorted array.
//
// We search arrays of book IDs (std::vector<int>), not whole books. Once we
// find an ID, main.cpp gets the full book from the hash table. This keeps
// one copy of each book in memory instead of three.
//
// THE THREE WAYS WE SEARCH BY BOOK ID:
//   Linear search  on the UNSORTED array  -> O(n)      checks every ID one by one
//   Binary search  on the SORTED array    -> O(log n)  cuts the array in half each step
//   Hash table lookup (in main.cpp)       -> O(1)      jumps straight to the ID

#pragma once

#include <string>
#include <vector>

// ---------- LINEAR SEARCH: O(n) ----------
// Checks every ID from the start until it finds the target.
// Works on any array, sorted or not.
// Returns the position of the target, or -1 if it isn't there.
inline int linearSearch(const std::vector<int>& ids, int target) {
    for (int i = 0; i < (int)ids.size(); i++) {
        if (ids[i] == target) {
            return i;  // found it
        }
    }
    return -1;  // checked everything, not there
}

// ---------- BINARY SEARCH: O(log n) ----------
// Only works on a SORTED array (smallest to largest).
// Look at the middle. If the target is bigger, throw away the left half.
// If it's smaller, throw away the right half. Repeat.
// A million IDs take at most about 20 steps, because 2^20 is about a million.
// Returns the position of the target, or -1 if it isn't there.
inline int binarySearch(const std::vector<int>& sortedIds, int target) {
    int left = 0;
    int right = (int)sortedIds.size() - 1;
    while (left <= right) {
        int middle = left + (right - left) / 2;
        if (sortedIds[middle] == target) {
            return middle;  // found it
        } else if (sortedIds[middle] < target) {
            left = middle + 1;  // target is in the right half
        } else {
            right = middle - 1;  // target is in the left half
        }
    }
    return -1;  // the halves ran out, not there
}

// ---------- KEEPING THE SORTED ARRAY SORTED ----------

// Finds where a new ID should go so the array stays sorted.
// Uses the same halving idea as binary search, so finding the spot is O(log n).
inline int findInsertSpot(const std::vector<int>& sortedIds, int id) {
    int left = 0;
    int right = (int)sortedIds.size();
    while (left < right) {
        int middle = left + (right - left) / 2;
        if (sortedIds[middle] < id) {
            left = middle + 1;
        } else {
            right = middle;
        }
    }
    return left;
}

// SORTED ARRAY INSERT: O(n)
// Finding the spot is fast (O(log n)), but every ID after it has to move
// over by one to make room, which is O(n).
inline void insertSorted(std::vector<int>& sortedIds, int id) {
    int spot = findInsertSpot(sortedIds, id);
    sortedIds.insert(sortedIds.begin() + spot, id);
}

// SORTED ARRAY DELETE: O(n)
// Binary search finds it in O(log n), then every ID after it moves back by one.
// Returns true if it was found and removed.
inline bool removeSorted(std::vector<int>& sortedIds, int id) {
    int spot = binarySearch(sortedIds, id);
    if (spot == -1) {
        return false;
    }
    sortedIds.erase(sortedIds.begin() + spot);
    return true;
}

// ---------- FIND EVERY ID THAT STARTS WITH SOME DIGITS: O(n) ----------
// Example: "87" matches 87, 870, 8712, 87005, and so on.
// We go through the sorted array and check the first digits of each ID.
// Because the array is sorted, the first match is the first occurrence,
// and we keep going to collect all of them.
inline std::vector<int> findIdsStartingWith(const std::vector<int>& sortedIds, const std::string& digits) {
    std::vector<int> matches;
    for (int id : sortedIds) {
        std::string idText = std::to_string(id);
        if (idText.substr(0, digits.size()) == digits) {
            matches.push_back(id);
        }
    }
    return matches;
}

// UNSORTED ARRAY DELETE: O(n)
// Linear search to find it (O(n)), then everything after it moves back by one.
// Returns true if it was found and removed.
inline bool removeUnsorted(std::vector<int>& ids, int id) {
    int spot = linearSearch(ids, id);
    if (spot == -1) {
        return false;
    }
    ids.erase(ids.begin() + spot);
    return true;
}
