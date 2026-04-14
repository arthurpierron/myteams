/*
** EPITECH PROJECT, 2025
** G-NWP-400-LIL-4-1-myteams-15
** File description:
** models.hpp
*/

#pragma once

#include "protocol.hpp"
#include <string>
#include <cstring>
#include <ctime>

struct Team {
    char uuid[Protocol::UUID_LENGTH];
    char name[Protocol::MAX_NAME_LENGTH];
    char description[Protocol::MAX_DESCRIPTION_LENGTH];
    Team() {
        std::memset(uuid, 0, Protocol::UUID_LENGTH);
        std::memset(name, 0, Protocol::MAX_NAME_LENGTH);
        std::memset(description, 0, Protocol::MAX_DESCRIPTION_LENGTH);
    }
};

struct Subscription {
    char userUuid[Protocol::UUID_LENGTH];
    char teamUuid[Protocol::UUID_LENGTH];
};

struct Channel {
    char uuid[Protocol::UUID_LENGTH];
    char teamUuid[Protocol::UUID_LENGTH];
    char name[Protocol::MAX_NAME_LENGTH];
    char description[Protocol::MAX_DESCRIPTION_LENGTH];
};


struct Thread {
    char uuid[Protocol::UUID_LENGTH];
    char channelUuid[Protocol::UUID_LENGTH];
    char authorUuid[Protocol::UUID_LENGTH];
    char title[Protocol::MAX_NAME_LENGTH];
    char body[Protocol::MAX_BODY_LENGTH];
    time_t timestamp;
};

struct Reply {
    char threadUuid[Protocol::UUID_LENGTH];
    char authorUuid[Protocol::UUID_LENGTH];
    char body[Protocol::MAX_BODY_LENGTH];
    time_t timestamp;
};

struct PrivateMessage {
    char senderUuid[Protocol::UUID_LENGTH];
    char receiverUuid[Protocol::UUID_LENGTH];
    char body[Protocol::MAX_BODY_LENGTH];
    time_t timestamp;
};