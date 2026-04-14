/*
** EPITECH PROJECT, 2025
** G-NWP-400-LIL-4-1-myteams-15
** File description:
** user.hpp
*/

#pragma once

#include "../../include/protocol.hpp"
#include <string>
#include <cstring>

struct User {
    char uuid[Protocol::UUID_LENGTH];
    char name[Protocol::MAX_NAME_LENGTH];
    bool isLoggedIn;

    User() {
        std::memset(uuid, 0, Protocol::UUID_LENGTH);
        std::memset(name, 0, Protocol::MAX_NAME_LENGTH);
        isLoggedIn = false;
    }
    
    User(const std::string& userUuid, const std::string& userName) {
        std::memset(uuid, 0, Protocol::UUID_LENGTH);
        std::memset(name, 0, Protocol::MAX_NAME_LENGTH);
        
        std::strncpy(uuid, userUuid.c_str(), Protocol::UUID_LENGTH - 1);
        std::strncpy(name, userName.c_str(), Protocol::MAX_NAME_LENGTH - 1);
        isLoggedIn = false;
    }
};