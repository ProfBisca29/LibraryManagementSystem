// Dataset.h
// Reading and writing our CSV files.
//
// DATA STRUCTURE: std::vector<Book>
//   A vector is a dynamic array. We use it to hold the books while we read
//   them from a file, make copies, shuffle them and save them.
//   Adding to the end of a vector (push_back) is O(1).

#pragma once

#include <fstream>
#include <string>
#include <vector>

#include "Book.h"

// CMakeLists.txt sets DATA_DIR to our data folder, so the programs can find
// the CSV files on any computer.
#ifndef DATA_DIR
#define DATA_DIR "data"
#endif

// Splits one line of a CSV file into its fields.
// Some titles have commas in them, so CSV files put those in quotes:
//   0439136350,"Harry Potter, Book 3",J. K. Rowling,1999
// We only split on commas that are NOT inside quotes.
inline std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    bool inQuotes = false;

    for (size_t i = 0; i < line.size(); i++) {
        char c = line[i];
        if (c == '"') {
            if (inQuotes && i + 1 < line.size() && line[i + 1] == '"') {
                current += '"';  // two quotes in a row means one real quote
                i++;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (c == ',' && !inQuotes) {
            fields.push_back(current);  // end of this field
            current = "";
        } else if (c != '\r') {
            current += c;
        }
    }
    fields.push_back(current);  // the last field
    return fields;
}

// Gets text ready to write into a CSV file.
// If it has a comma or quote, we wrap it in quotes so splitCsvLine can read it back.
inline std::string csvField(const std::string& text) {
    std::string field;
    if (text.find(',') == std::string::npos && text.find('"') == std::string::npos) {
        field = text;
        return field;
    }
    field = "\"";
    for (char c : text) {
        if (c == '"') {
            field += "\"\"";
        } else {
            field += c;
        }
    }
    field += "\"";
    return field;
}

// Reads Kaggle's Books.csv into a vector.
// Kaggle has 8 columns: ISBN, Title, Author, Year, Publisher, and 3 image links.
// A few rows are broken (a publisher name ended up in the year column), so we
// skip any row that doesn't have 8 columns or doesn't have a number for the year.
inline std::vector<Book> loadKaggleBooks(const std::string& path, int& skipped) {
    std::vector<Book> books;
    skipped = 0;

    std::ifstream file(path);
    std::string line;
    std::getline(file, line);  // skip the header row

    while (std::getline(file, line)) {
        std::vector<std::string> fields = splitCsvLine(line);
        if (fields.size() != 8) {
            skipped++;
            continue;
        }

        Book book;
        book.isbn = fields[0];
        book.title = fields[1];
        book.author = fields[2];
        try {
            book.year = std::stoi(fields[3]);
        } catch (...) {
            skipped++;  // the year wasn't a number, so this row is broken
            continue;
        }

        books.push_back(book);  // add to the end of the vector: O(1)
    }
    return books;
}

// Saves every copy to a CSV file, one copy per line.
inline void saveLibrary(const std::string& path, const std::vector<Book>& books) {
    std::ofstream file(path);
    file << "CopyID,ISBN,Title,Author,Year,BorrowedBy\n";
    for (const Book& book : books) {
        file << book.copyId << ","
             << csvField(book.isbn) << ","
             << csvField(book.title) << ","
             << csvField(book.author) << ","
             << book.year << ","
             << csvField(book.borrowedBy) << "\n";
    }
}

// Reads library_1M.csv (made by generate_dataset) back into a vector.
inline std::vector<Book> loadLibrary(const std::string& path) {
    std::vector<Book> books;

    std::ifstream file(path);
    std::string line;
    std::getline(file, line);  // skip the header row

    while (std::getline(file, line)) {
        std::vector<std::string> fields = splitCsvLine(line);
        if (fields.size() != 6) {
            continue;
        }

        Book book;
        book.copyId = std::stoi(fields[0]);
        book.isbn = fields[1];
        book.title = fields[2];
        book.author = fields[3];
        book.year = std::stoi(fields[4]);
        book.borrowedBy = fields[5];

        books.push_back(book);  // add to the end of the vector: O(1)
    }
    return books;
}
