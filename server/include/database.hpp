/*
** EPITECH PROJECT, 2025
** G-NWP-400-LIL-4-1-myteams-15
** File description:
** database.hpp
*/

#pragma once

#include "user.hpp"
#include <vector>
#include <string>

class Database {
public:
    Database();
    ~Database();

    void loadFromFile();
    void saveToFile() const;

    User* getUserByUuid(const std::string& uuid);
    User* getUserByName(const std::string& name);
    User* createUser(const std::string& name);
    
    void logoutAllUsers();

private:
    std::vector<User> _users;
    const std::string _saveFileName = "myteams.save";
};