// User.h
// One library member who can borrow books.
//
// Users are kept in their own hash table in main.cpp:
//   std::unordered_map<int, User>   key = user ID, value = the User
// so finding, adding, editing and removing a user are all O(1) on average.

#pragma once

#include <string>

struct User {
    int userId = 0;
    std::string name;
    std::string email;
    int booksOut = 0;  // how many books this user has borrowed right now

    // Builds one line of text describing this user, for printing.
    std::string toString() const {
        std::string info = "User #" + std::to_string(userId) + " | " + name;
        if (email != "") {
            info += " | " + email;  // email is optional
        }
        info += " | books out: " + std::to_string(booksOut);
        return info;
    }
};
