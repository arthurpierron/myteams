/*
** EPITECH PROJECT, 2025
** G-NWP-400-LIL-4-1-myteams-15
** File description:
** Client.cpp
*/

#include "Client.hpp"
#include <iostream>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

Client::Client(const std::string &ip, int port) : _ip(ip), _port(port), _fd(-1), _running(false) {}

Client::~Client() {
    if (_fd != -1) {
        close(_fd);
        std::cout << "Socket fermé proprement." << std::endl;
    }
}

void Client::connectToServer() {
    _fd = socket(AF_INET, SOCK_STREAM, 0);
    if (_fd < 0)
        throw std::runtime_error("Impossible de créer le socket");

    struct sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(_port);

    if (inet_pton(AF_INET, _ip.c_str(), &addr.sin_addr) <= 0)
        throw std::runtime_error("Adresse IP invalide");

    if (connect(_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0)
        throw std::runtime_error("Connexion échouée");

    std::cout << "Connecté au serveur !" << std::endl;
}

bool Client::handleUserInput() {
    std::string line;
    if (!std::getline(std::cin, line))
        return false;

    parseCommand(line);
    return true;
}

bool Client::handleServerMessage() {
    Protocol::PacketHeader header;

    ssize_t headerSize = read(_fd, &header, sizeof(header));
    if (headerSize <= 0) {
        std::cout << "Déconnecté du serveur." << std::endl;
        return false;
    }

    std::vector<char> bodyBuffer(header.bodyLength);
    if (header.bodyLength > 0) {
        ssize_t bodySize = read(_fd, bodyBuffer.data(), header.bodyLength);
        if (bodySize <= 0) {
            std::cout << "Erreur lors de la lecture des données du serveur." << std::endl;
            return false;
        }
    }

    switch (header.command) {
        
        case Protocol::OpCode::LOGIN_RES: {
            Protocol::LoginRes* response = reinterpret_cast<Protocol::LoginRes*>(bodyBuffer.data());
            
            if (response->status == 1) {
                client_event_logged_in(response->userUuid, _pendingUsername.c_str());
            } else {
                std::cout << "Erreur: Le serveur a refusé la connexion." << std::endl;
            }
            break;
        }
        default:
            std::cout << "[DEBUG] Paquet reçu avec un OpCode inconnu." << std::endl;
            break;
    }

    return true;
}

void Client::run() {
    connectToServer();
    _running = true;

    _fds[0].fd = STDIN_FILENO;
    _fds[0].events = POLLIN;
    _fds[1].fd = _fd;
    _fds[1].events = POLLIN;

    while (_running) {
        if (poll(_fds, 2, -1) < 0)
            break;

        if (_fds[0].revents & POLLIN)
            _running = handleUserInput();
        if (_running && (_fds[1].revents & POLLIN))
            _running = handleServerMessage();
    }
}