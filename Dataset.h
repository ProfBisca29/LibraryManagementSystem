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

#include <fstream>
#include <string>
#include <vector>

#include "Book.h"

// CMakeLists.txt sets DATA_DIR to our data folder, so the programs can find
// the files on any computer.
#ifndef DATA_DIR
#define DATA_DIR "data"
#endif

// ---------- reading the Goodreads JSON file ----------

// Adds one character code (like é = é) to the text as UTF-8,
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
                addUtf8(value, code);  // é becomes é
                pos += 6;
                continue;
            } else if (next == 'n' || next == 't' || next == 'r') {
                value += ' ';  // line breaks and tabs become a space
            } else {
                value += next;  // \" becomes "  and  \\ becomes \  .
            }
            pos += 2;
        } else {
            value += c;
            pos++;
        }
    }
    return value;
}

// Turns a date like "2004-09" or "2003-06-21" into the year 2004.
// Returns 0 if the date is empty or doesn't start with 4 digits.
inline int yearFrom(const std::string& date) {
    int year = 0;
    if (date.size() < 4) {
        return year;
    }
    for (int i = 0; i < 4; i++) {
        if (date[i] < '0' || date[i] > '9') {
            return year;
        }
    }
    year = std::stoi(date.substr(0, 4));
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

// ---------- reading and writing our own CSV file ----------

// Splits one line of a CSV file into its fields.
// Some titles have commas in them, so CSV files put those in quotes:
//   2,"Harry Potter, Book 5",J.K. Rowling,2004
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

// Saves every book to a CSV file, one book per line.
inline void saveLibrary(const std::string& path, const std::vector<Book>& books) {
    std::ofstream file(path);
    file << "BookID,ISBN,Title,Author,Year,BorrowedBy\n";
    for (const Book& book : books) {
        file << book.bookId << ","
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
