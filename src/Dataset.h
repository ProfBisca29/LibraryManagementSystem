// Dataset.h
// Reading and writing our data files.
//
// DATA STRUCTURE: std::vector<Book>
//   A vector is a dynamic array. We use it to hold the books while we read
//   them from a file, shuffle them and save them.
//   Adding to the end of a vector (push_back) is O(1).
//
// Our data comes from the Kaggle "Large books metadata dataset" (Goodreads).
// Its books.json file has one book per line, written in JSON, like this:
//   {"id": "2", "title": "Harry Potter and the Order of the Phoenix ...", "author_name": "J.K. Rowling", ...}
// We pulled the first 1.1 million lines out into data/books_1M.json.

#pragma once

#include <filesystem>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>

#include "Book.h"

// CMakeLists.txt sets DATA_DIR to our data folder, so the programs can find
// the files on any computer.
#ifndef DATA_DIR
#define DATA_DIR "data"
#endif

// ---------- reading the Goodreads JSON file ----------

// Adds one character code (like \u00e9, which means é) to the text as UTF-8,
// which is how letters like é are stored in a file.
inline void addUtf8(std::string& text, unsigned int code) {
    if (code < 0x80) {
        text += (char)code;
    } else if (code < 0x800) {
        text += (char)(0xC0 | (code >> 6));
        text += (char)(0x80 | (code & 0x3F));
    } else if (code >= 0xD800 && code <= 0xDFFF) {
        text += '?';  // emoji and other rare symbols, we just show ?
    } else {
        text += (char)(0xE0 | (code >> 12));
        text += (char)(0x80 | ((code >> 6) & 0x3F));
        text += (char)(0x80 | (code & 0x3F));
    }
}

// Finds a field in one line of JSON and returns its text value.
// Example: jsonText(line, "title") on  {"id": "2", "title": "Dune", ...}  returns  Dune
// Returns "" if the field isn't there or isn't text.
//
// It finds the FIRST place the field shows up. The fields we want (id, title,
// author_name, isbn, publication_date) come before any nested lists in each line,
// so the first match is always the right one.
inline std::string jsonText(const std::string& line, const std::string& key) {
    std::string value;
    size_t pos = line.find("\"" + key + "\":");
    if (pos == std::string::npos) {
        return value;  // field not found
    }
    pos += key.size() + 3;  // jump past "key":
    while (pos < line.size() && line[pos] == ' ') {
        pos++;  // skip spaces
    }
    if (pos >= line.size() || line[pos] != '"') {
        return value;  // the value isn't text (it's a number, list, etc.)
    }
    pos++;  // skip the opening quote

    // Read until the closing quote. A backslash means the next character is special.
    while (pos < line.size() && line[pos] != '"') {
        char c = line[pos];
        if (c == '\\' && pos + 1 < line.size()) {
            char next = line[pos + 1];
            if (next == 'u' && pos + 5 < line.size()) {
                unsigned int code = std::stoul(line.substr(pos + 2, 4), nullptr, 16);
                addUtf8(value, code);  // \u00e9 becomes é
                pos += 6;
                continue;
            } else if (next == 'n' || next == 't' || next == 'r') {
                value += ' ';  // line breaks and tabs become a space
            } else {
                value += next;  // \" becomes "  and  \\ becomes \  .
            }
            pos += 2;
        } else if (c == '\t') {
            value += ' ';  // a stray tab also becomes a space
            pos++;
        } else {
            value += c;
            pos++;
        }
    }
    return value;
}

// Turns a date like "2004-09" into the year 2004.
// stoi reads the number at the start and stops at the "-".
// If the date is empty or doesn't start with a number, stoi throws an error
// and we use 0, which means the year is unknown.
inline int yearFrom(const std::string& date) {
    int year = 0;
    try {
        year = std::stoi(date);
    } catch (...) {
        year = 0;
    }
    return year;
}

// Reads the Goodreads books file (one JSON book per line) into a vector.
// Books with no ID or no title get skipped and counted.
inline std::vector<Book> loadGoodreadsBooks(const std::string& path, int& skipped) {
    std::vector<Book> books;
    skipped = 0;

    std::ifstream file(path);
    std::string line;
    while (std::getline(file, line)) {
        Book book;
        std::string idText = jsonText(line, "id");
        book.title = jsonText(line, "title");
        if (idText == "" || book.title == "") {
            skipped++;  // no ID or no title, so we can't use it
            continue;
        }
        try {
            book.bookId = std::stoi(idText);
        } catch (...) {
            skipped++;  // the ID wasn't a number
            continue;
        }
        book.author = jsonText(line, "author_name");
        book.isbn = jsonText(line, "isbn");
        book.year = yearFrom(jsonText(line, "publication_date"));
        if (book.year == 0) {
            book.year = yearFrom(jsonText(line, "original_publication_date"));
        }

        books.push_back(book);  // add to the end of the vector: O(1)
    }
    return books;
}

// ---------- reading and writing our own library file ----------
//
// Our file (library_1M.csv) puts a TAB between fields instead of a comma.
// Lots of titles have commas in them, like "Harry Potter, Book 5", but no title
// ever has a tab, because jsonText turns tabs into spaces. So splitting on tabs
// is always safe, and we don't need any special quote handling.

// Splits one line of our file into its fields, cutting at every tab.
inline std::vector<std::string> splitLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    for (char c : line) {
        if (c == '\t') {
            fields.push_back(current);  // end of this field
            current = "";
        } else if (c != '\r') {
            current += c;
        }
    }
    fields.push_back(current);  // the last field
    return fields;
}

// Builds one line of our file for a book, with tabs between the fields.
inline std::string bookLine(const Book& book) {
    std::string line = std::to_string(book.bookId) + "\t" + book.isbn + "\t" + book.title + "\t"
                     + book.author + "\t" + std::to_string(book.year) + "\t" + book.borrowedBy;
    return line;
}

// Saves every book to our file, one book per line, with tabs between fields.
inline void saveLibrary(const std::string& path, const std::vector<Book>& books) {
    std::ofstream file(path);
    file << "BookID\tISBN\tTitle\tAuthor\tYear\tBorrowedBy\n";
    for (const Book& book : books) {
        file << bookLine(book) << "\n";
    }
}

// CONNECTING THE FRONT END TO THE FILE:
// Saves every book back to library_1M.csv after a change (add, edit, remove,
// borrow, return), so the change is still there the next time the program opens.
// It goes in the order of the unsorted array, which is the file's order. O(n).
inline void saveCatalog(const std::string& path, const std::vector<int>& idArray,
                        std::unordered_map<int, Book>& catalog) {
    std::ofstream file(path);
    file << "BookID\tISBN\tTitle\tAuthor\tYear\tBorrowedBy\n";
    for (int id : idArray) {
        file << bookLine(catalog[id]) << "\n";
    }
}

// The first time the program runs, makes a copy of the original file
// (data/library_1M_backup.csv), so we can always go back to the original books.
inline void backupOnce(const std::string& path, const std::string& backupPath) {
    if (!std::filesystem::exists(backupPath)) {
        std::filesystem::copy_file(path, backupPath);
    }
}

// Reads library_1M.csv back into a vector.
inline std::vector<Book> loadLibrary(const std::string& path) {
    std::vector<Book> books;

    std::ifstream file(path);
    std::string line;
    std::getline(file, line);  // skip the header row

    while (std::getline(file, line)) {
        std::vector<std::string> fields = splitLine(line);
        if (fields.size() != 6) {
            continue;
        }

        Book book;
        book.bookId = std::stoi(fields[0]);
        book.isbn = fields[1];
        book.title = fields[2];
        book.author = fields[3];
        book.year = std::stoi(fields[4]);
        book.borrowedBy = fields[5];

        books.push_back(book);  // add to the end of the vector: O(1)
    }
    return books;
}
