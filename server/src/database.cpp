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
        std::cerr << "[DATABASE] Erreur: Impossible d'ouvrir le fichier de sauvegarde." << std::endl;
        return;
    }
    size_t userCount = _users.size();
    file.write(reinterpret_cast<const char*>(&userCount), sizeof(userCount));
    if (userCount > 0) {
        file.write(reinterpret_cast<const char*>(_users.data()), userCount * sizeof(User));
    }
    
    file.close();
    std::cout << "[DATABASE] " << userCount << " utilisateurs sauvegardés." << std::endl;
}

void Database::loadFromFile() {
    std::ifstream file(_saveFileName, std::ios::binary);
    if (!file.is_open()) {
        std::cout << "[DATABASE] Aucun fichier de sauvegarde trouvé. Démarrage à vide." << std::endl;
        return;
    }

    size_t userCount = 0;
    if (file.read(reinterpret_cast<char*>(&userCount), sizeof(userCount))) {
        _users.resize(userCount);
        if (userCount > 0) {
            file.read(reinterpret_cast<char*>(_users.data()), userCount * sizeof(User));
        }
        std::cout << "[DATABASE] " << userCount << " utilisateurs chargés." << std::endl;
    }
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