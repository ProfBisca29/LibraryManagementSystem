// Book.h
// One record in our library = one real book from the Goodreads dataset.
//
// Every book has its own real Goodreads ID (bookId). That ID is the KEY we
// use to search, borrow, return and delete.

#pragma once

#include <string>

struct Book {
    int bookId = 0;          // the book's real Goodreads ID
    std::string isbn;        // from Goodreads (can be empty)
    std::string title;       // from Goodreads
    std::string author;      // from Goodreads
    int year = 0;            // from Goodreads (0 means unknown)
    std::string borrowedBy;  // the ID of the user who has it, empty if it's available

    // Builds one line of text describing this book, for printing.
    std::string toString() const {
        std::string status = "Available";
        if (borrowedBy != "") {
            status = "Borrowed by user #" + borrowedBy;
        }
        std::string info = "#" + std::to_string(bookId) + " | " + title + " | "
                         + author + " | " + std::to_string(year) + " | " + status;
        return info;
    }
};
