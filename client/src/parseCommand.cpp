/*
** EPITECH PROJECT, 2025
** G-NWP-400-LIL-4-1-myteams-15
** File description:
** parseCommand.cpp
*/

#include "Client.hpp"
#include <iostream>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

void Client::sendPacket(Protocol::OpCode code, const void* data, uint16_t size) {
    Protocol::PacketHeader header(code, size);
    
    if (write(_fd, &header, sizeof(header)) < 0) {
        throw std::runtime_error("Connexion perdue lors de l'envoi de l'en-tête");
    }
    
    if (size > 0 && data != nullptr) {
        if (write(_fd, data, size) < 0) {
            throw std::runtime_error("Connexion perdue lors de l'envoi des données");
        }
    }
}

void Client::parseCommand(const std::string& input) {
    if (input.empty()) return;

    if (input.find("/login") == 0) {
        size_t startQuote = input.find('"');
        size_t endQuote = input.rfind('"');
        if (startQuote != std::string::npos && endQuote != std::string::npos && startQuote != endQuote) {
            std::string pseudo = input.substr(startQuote + 1, endQuote - startQuote - 1);
            Protocol::LoginReq req(pseudo);
            _pendingUsername = pseudo;
            sendPacket(Protocol::OpCode::LOGIN_REQ, &req, sizeof(req));
            
            std::cout << "[DEBUG] Paquet envoyé : Demande de login pour '" << pseudo << "'" << std::endl;
        } else {
            std::cout << "Syntaxe incorrecte. Essayez : /login \"votre_pseudo\"" << std::endl;
        }
    }
    else if (input == "/logout") {
        std::cout << "[DEBUG] Envoi de la demande de déconnexion..." << std::endl;
        sendPacket(Protocol::OpCode::LOGOUT_REQ, nullptr, 0);
    }
    else {
        std::cout << "Commande non reconnue." << std::endl;
    }
}