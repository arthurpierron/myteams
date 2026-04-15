/*
** EPITECH PROJECT, 2025
** G-NWP-400-LIL-4-1-myteams-15
** File description:
** database.cpp
*/

#include "database.hpp"
#include <fstream>
#include <iostream>
#include <uuid/uuid.h>
#include <algorithm>

Database::Database() {
    loadFromFile();
    logoutAllUsers();
}

Database::~Database() {
    saveToFile();
}

void Database::saveToFile() const {
    std::ofstream file(_saveFileName, std::ios::binary);
    if (!file.is_open()) {
        std::cout << "[DATABASE] Erreur: Impossible d'ouvrir le fichier de sauvegarde." << std::endl;
        return;
    }
    
    auto saveVector = [&file](const auto& vec) {
        size_t count = vec.size();
        file.write(reinterpret_cast<const char*>(&count), sizeof(count));
        if (count > 0)
            file.write(reinterpret_cast<const char*>(vec.data()), count * sizeof(vec[0]));
    };
    
    saveVector(_users);
    saveVector(_teams);
    saveVector(_subscriptions);
    saveVector(_channels);
    saveVector(_threads);
    saveVector(_replies);
    saveVector(_privateMessages);

    file.close();
}

void Database::loadFromFile() {
    std::ifstream file(_saveFileName, std::ios::binary);
    if (!file.is_open()) {
        return;
    }
    
    auto loadVector = [&file](auto& vec) {
        size_t count = 0;
        if (file.read(reinterpret_cast<char*>(&count), sizeof(count))) {
            vec.resize(count);
            if (count > 0)
                file.read(reinterpret_cast<char*>(vec.data()), count * sizeof(vec[0]));
        }
    };
    
    loadVector(_users);
    for (const auto& user : _users)
        server_event_user_loaded(user.uuid, user.name);
        
    loadVector(_teams);
    loadVector(_subscriptions);
    loadVector(_channels);
    loadVector(_threads);
    loadVector(_replies);
    loadVector(_privateMessages);

    file.close();
}

User* Database::getUserByName(const std::string& name) {
    for (auto& user : _users) {
        if (std::string(user.name) == name) {
            return &user;
        }
    }
    return nullptr;
}

User* Database::getUserByUuid(const std::string& uuid) {
    for (auto& user : _users) {
        if (std::string(user.uuid) == uuid)
            return &user;
    }
    return nullptr;
}

User* Database::createUser(const std::string& name) {
    uuid_t binuuid;
    char uuidStr[37];
    uuid_generate_random(binuuid);
    uuid_unparse_lower(binuuid, uuidStr);
    _users.emplace_back(std::string(uuidStr), name);
    return &_users.back();
}

void Database::logoutAllUsers() {
    for (auto& user : _users) {
        user.isLoggedIn = false;
    }
}

Team* Database::createTeam(const std::string& name, const std::string& description) {
    Team newTeam;
    uuid_t binuuid;
    char uuidStr[37];
    uuid_generate_random(binuuid);
    uuid_unparse_lower(binuuid, uuidStr);

    std::strncpy(newTeam.uuid, uuidStr, Protocol::UUID_LENGTH - 1);
    std::strncpy(newTeam.name, name.c_str(), Protocol::MAX_NAME_LENGTH - 1);
    std::strncpy(newTeam.description, description.c_str(), Protocol::MAX_DESCRIPTION_LENGTH - 1);

    _teams.push_back(newTeam);
    return &_teams.back();
}

Team* Database::getTeamByUuid(const std::string& uuid) {
    for (auto& team : _teams) {
        if (std::string(team.uuid) == uuid)
            return &team;
    }
    return nullptr;
}

Channel* Database::createChannel(const std::string& teamUuid, const std::string& name, const std::string& description) {
    Channel newChannel;
    
    uuid_t binuuid;
    char uuidStr[37];
    uuid_generate_random(binuuid);
    uuid_unparse_lower(binuuid, uuidStr);

    std::strncpy(newChannel.uuid, uuidStr, Protocol::UUID_LENGTH - 1);
    std::strncpy(newChannel.teamUuid, teamUuid.c_str(), Protocol::UUID_LENGTH - 1);
    std::strncpy(newChannel.name, name.c_str(), Protocol::MAX_NAME_LENGTH - 1);
    std::strncpy(newChannel.description, description.c_str(), Protocol::MAX_DESCRIPTION_LENGTH - 1);

    _channels.push_back(newChannel);
    return &_channels.back();
}

Thread* Database::createThread(const std::string& channelUuid, const std::string& authorUuid, const std::string& title, const std::string& body) {
    Thread newThread;

    uuid_t binuuid;
    char uuidStr[37];
    uuid_generate_random(binuuid);
    uuid_unparse_lower(binuuid, uuidStr);

    std::strncpy(newThread.uuid, uuidStr, Protocol::UUID_LENGTH - 1);
    std::strncpy(newThread.channelUuid, channelUuid.c_str(), Protocol::UUID_LENGTH - 1);
    std::strncpy(newThread.authorUuid, authorUuid.c_str(), Protocol::UUID_LENGTH - 1);
    std::strncpy(newThread.title, title.c_str(), Protocol::MAX_NAME_LENGTH - 1);
    std::strncpy(newThread.body, body.c_str(), Protocol::MAX_BODY_LENGTH - 1);
    newThread.timestamp = std::time(nullptr);
    _threads.push_back(newThread);
    return &_threads.back();
}

bool Database::subscribeUserToTeam(const std::string& userUuid, const std::string& teamUuid) {
    if (isUserSubscribed(userUuid, teamUuid))
        return false;
    Subscription sub;
    std::strncpy(sub.userUuid, userUuid.c_str(), Protocol::UUID_LENGTH - 1);
    std::strncpy(sub.teamUuid, teamUuid.c_str(), Protocol::UUID_LENGTH - 1);
    _subscriptions.push_back(sub);
    return true;
}

bool Database::unsubscribeUserFromTeam(const std::string& userUuid, const std::string& teamUuid) {
    auto it = std::remove_if(_subscriptions.begin(), _subscriptions.end(), 
        [&](const Subscription& sub) {
            return std::string(sub.userUuid) == userUuid && std::string(sub.teamUuid) == teamUuid;
        });
    if (it != _subscriptions.end()) {
        _subscriptions.erase(it, _subscriptions.end());
        return true;
    }
    return false;
}

bool Database::isUserSubscribed(const std::string& userUuid, const std::string& teamUuid) const {
    for (const auto& sub : _subscriptions) {
        if (std::string(sub.userUuid) == userUuid && std::string(sub.teamUuid) == teamUuid) {
            return true;
        }
    }
    return false;
}

void Database::createPrivateMessage(const std::string& senderUuid, const std::string& receiverUuid, const std::string& body) {
    PrivateMessage msg;
    std::memset(&msg, 0, sizeof(msg));
    std::strncpy(msg.senderUuid, senderUuid.c_str(), Protocol::UUID_LENGTH - 1);
    std::strncpy(msg.receiverUuid, receiverUuid.c_str(), Protocol::UUID_LENGTH - 1);
    std::strncpy(msg.body, body.c_str(), Protocol::MAX_BODY_LENGTH - 1);
    msg.timestamp = std::time(nullptr);

    _privateMessages.push_back(msg);
}

Thread* Database::getThreadByUuid(const std::string& uuid) {
    for (auto& thread : _threads) {
        if (std::string(thread.uuid) == uuid) return &thread;
    }
    return nullptr;
}

Reply* Database::createReply(const std::string& threadUuid, const std::string& authorUuid, const std::string& body) {
    Reply newReply;
    
    std::strncpy(newReply.threadUuid, threadUuid.c_str(), Protocol::UUID_LENGTH - 1);
    std::strncpy(newReply.authorUuid, authorUuid.c_str(), Protocol::UUID_LENGTH - 1);
    std::strncpy(newReply.body, body.c_str(), Protocol::MAX_BODY_LENGTH - 1);
    
    newReply.timestamp = std::time(nullptr);

    _replies.push_back(newReply);
    return &_replies.back();
}

const std::vector<User>& Database::getUsers() const {
    return _users;
}

std::vector<Team*> Database::getTeamsForUser(const std::string& userUuid) {
    std::vector<Team*> result;
    for (const auto& sub : _subscriptions) {
        if (std::string(sub.userUuid) == userUuid) {
            Team* team = getTeamByUuid(sub.teamUuid);
            if (team) result.push_back(team);
        }
    }
    return result;
}

std::vector<User*> Database::getUsersInTeam(const std::string& teamUuid) {
    std::vector<User*> result;
    for (const auto& sub : _subscriptions) {
        if (std::string(sub.teamUuid) == teamUuid) {
            User* user = getUserByUuid(sub.userUuid);
            if (user) result.push_back(user);
        }
    }
    return result;
}

std::vector<PrivateMessage> Database::getPrivateMessagesBetween(const std::string& user1, const std::string& user2) {
    std::vector<PrivateMessage> history;

    for (const auto& msg : _privateMessages) {
        std::string sender(msg.senderUuid);
        std::string receiver(msg.receiverUuid);
        if ((sender == user1 && receiver == user2) || (sender == user2 && receiver == user1)) {
            history.push_back(msg);
        }
    }
    std::sort(history.begin(), history.end(), [](const PrivateMessage& a, const PrivateMessage& b) {
        return a.timestamp < b.timestamp;
    });

    return history;
}

const std::vector<Team>& Database::getTeams() const {
    return _teams;
}

std::vector<Channel> Database::getChannelsByTeam(const std::string& teamUuid) {
    std::vector<Channel> result;
    for (const auto& ch : _channels) {
        if (std::string(ch.teamUuid) == teamUuid) result.push_back(ch);
    }
    return result;
}

std::vector<Thread> Database::getThreadsByChannel(const std::string& channelUuid) {
    std::vector<Thread> result;
    for (const auto& th : _threads) {
        if (std::string(th.channelUuid) == channelUuid) result.push_back(th);
    }
    return result;
}

std::vector<Reply> Database::getRepliesByThread(const std::string& threadUuid) {
    std::vector<Reply> result;
    for (const auto& rep : _replies) {
        if (std::string(rep.threadUuid) == threadUuid) result.push_back(rep);
    }
    return result;
}

Channel* Database::getChannelByUuid(const std::string& uuid) {
    for (auto& ch : _channels) {
        if (std::string(ch.uuid) == uuid) return &ch;
    }
    return nullptr;
}