// Book.h
// One record in our library = one physical copy of a book.
//
// Real libraries own several copies of the same book, and each copy has its
// own barcode. So every copy gets its own copyId, and that ID is the KEY we
// use to search, borrow, return and delete.

#pragma once

#include <string>

struct Book {
    int copyId = 0;          // unique ID for this copy (like a barcode)
    std::string isbn;        // from Kaggle
    std::string title;       // from Kaggle
    std::string author;      // from Kaggle
    int year = 0;            // from Kaggle (0 means unknown)
    std::string borrowedBy;  // who has it right now, empty if it's available

    // Builds one line of text describing this copy, for printing.
    std::string toString() const {
        std::string status = "Available";
        if (borrowedBy != "") {
            status = "Borrowed by " + borrowedBy;
        }
        std::string info = "#" + std::to_string(copyId) + " | " + title + " | "
                         + author + " | " + std::to_string(year) + " | " + status;
        return info;
    }
};

