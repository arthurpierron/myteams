/*
** EPITECH PROJECT, 2025
** G-NWP-400-LIL-4-1-myteams-15
** File description:
** database.hpp
*/

#pragma once

#include "user.hpp"
#include "models.hpp"
#include <vector>
#include <string>

extern "C" {
    #include "logging_server.h"
}

class Database {
public:
    Database();
    ~Database();

    void loadFromFile();
    void saveToFile() const;

    User* getUserByUuid(const std::string& uuid);
    User* getUserByName(const std::string& name);
    User* createUser(const std::string& name);
    Team* Database::createTeam(const std::string& name, const std::string& description);
    Team* Database::getTeamByUuid(const std::string& uuid);
    Channel* Database::createChannel(const std::string& teamUuid, const std::string& name, const std::string& description);
    Thread* createThread(const std::string& channelUuid, const std::string& authorUuid, const std::string& title, const std::string& body);

    bool subscribeUserToTeam(const std::string& userUuid, const std::string& teamUuid);
    bool unsubscribeUserFromTeam(const std::string& userUuid, const std::string& teamUuid);
    bool isUserSubscribed(const std::string& userUuid, const std::string& teamUuid) const;
    std::vector<Team*> getTeamsForUser(const std::string& userUuid);
    std::vector<User*> getUsersInTeam(const std::string& teamUuid);

    void Database::createPrivateMessage(const std::string& senderUuid, const std::string& receiverUuid, const std::string& body);
    
    void logoutAllUsers();

private:
    std::vector<User> _users;
    const std::string _saveFileName = "myteams.save";
    std::vector<User> _users;
    std::vector<Team> _teams;
    std::vector<Subscription> _subscriptions;
    std::vector<Channel> _channels;
    std::vector<Thread> _threads;
    std::vector<Reply> _replies;
    std::vector<PrivateMessage> _privateMessages;
};