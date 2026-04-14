/*
** EPITECH PROJECT, 2026
** My Teams - Server Implementation
*/

#include "server.hpp"
#include <iostream>
#include <unistd.h>
#include <sys/socket.h>

Server::Server(int port) : _port(port), _serverSocket(-1) {
    setupSocket();
}

Server::~Server() {
    for (auto& pfd : _pollFds) {
        if (pfd.fd != -1) {
            close(pfd.fd);
        }
    }
}

void Server::setupSocket() {
    _serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (_serverSocket < 0)
        throw std::runtime_error("Socket creation failed");

    int opt = 1;
    setsockopt(_serverSocket, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(_port);

    if (bind(_serverSocket, (struct sockaddr*)&address, sizeof(address)) < 0)
        throw std::runtime_error("Bind failed");

    if (listen(_serverSocket, 10) < 0)
        throw std::runtime_error("Listen failed");
    _pollFds.push_back({_serverSocket, POLLIN, 0});
    std::cout << "Serveur demarre sur le port " << _port << std::endl;
}

void Server::handleNewConnection() {
    sockaddr_in clientAddr{};
    socklen_t addrLen = sizeof(clientAddr);
    
    int newSocket = accept(_serverSocket, (struct sockaddr*)&clientAddr, &addrLen);
    if (newSocket < 0) {
        std::cerr << "Erreur d'acceptation de connexion" << std::endl;
        return;
    }

    std::cout << "Nouveau client connecte (fd: " << newSocket << ")" << std::endl;
    _pollFds.push_back({newSocket, POLLIN, 0});
}

void Server::handleClientMessage(size_t index) {
    int clientFd = _pollFds[index].fd;
    Protocol::PacketHeader header;
    
    ssize_t bytesRead = read(clientFd, &header, sizeof(header));

    if (bytesRead <= 0) {
        std::cout << "[RESEAU] Client deconnecte (fd: " << clientFd << ")" << std::endl;
        close(clientFd);
        _pollFds.erase(_pollFds.begin() + index);
        return;
    }

    switch (header.command) {
        case Protocol::OpCode::LOGIN_REQ:
            handleLoginRequest(clientFd, header);
            break;
        case Protocol::OpCode::SEND_MSG_REQ:
            handleSendMsgRequest(clientFd, header);
            break;
        case Protocol::OpCode::LOGOUT_REQ:
            handleLogoutRequest(clientFd, header);
            break;
        default:
            handleUnknownCommand(clientFd, header);
            break;
    }
}

void Server::handleLoginRequest(int clientFd, const Protocol::PacketHeader& header) {
    Protocol::LoginReq loginReq;
    read(clientFd, &loginReq, header.bodyLength);

    std::string userName(loginReq.userName);
    std::cout << "[LOGIN] Demande de connexion reçue pour : " << userName << std::endl;
    User* user = _db.getUserByName(userName);
    
    if (user == nullptr) {
        user = _db.createUser(userName);
        std::cout << "[DATABASE] Nouvel utilisateur créé avec l'UUID : " << user->uuid << std::endl;
    } else {
        std::cout << "[DATABASE] Utilisateur existant reconnu." << std::endl;
    }
    user->isLoggedIn = true;
    Protocol::LoginRes responsePayload(0, user->uuid);
    Protocol::PacketHeader responseHeader(Protocol::OpCode::LOGIN_RES, sizeof(responsePayload));
    write(clientFd, &responseHeader, sizeof(responseHeader));
    write(clientFd, &responsePayload, sizeof(responsePayload));
    
    std::cout << "[LOGIN] Réponse envoyée au client." << std::endl;
}

void Server::handleSendMsgRequest(int clientFd, const Protocol::PacketHeader& header) {
    Protocol::SendMsgReq msgReq;
    read(clientFd, &msgReq, header.bodyLength);

    std::cout << "[MESSAGE] Message du fd " << clientFd 
              << " à destination de " << msgReq.targetUuid 
              << " : " << msgReq.messageBody << std::endl;

    // TODO: Trouver le socket du destinataire via son UUID et lui envoyer un NEW_MSG_EVT
}

void Server::handleLogoutRequest(int clientFd, const Protocol::PacketHeader& header) {
    (void)header;
    std::cout << "[LOGOUT] Le client sur le fd " << clientFd << " se déconnecte proprement." << std::endl;
    
    // TODO: Mettre le statut isLoggedIn à false dans la BDD
}

void Server::handleUnknownCommand(int clientFd, const Protocol::PacketHeader& header) {
    std::cerr << "[ERREUR] Commande inconnue reçue : 0x" 
              << std::hex << static_cast<int>(header.command) << std::dec << std::endl;
              
    if (header.bodyLength > 0) {
        char trash[1024];
        read(clientFd, trash, header.bodyLength);
    }
}

void Server::run() {
    while (true) {
        if (poll(_pollFds.data(), _pollFds.size(), -1) < 0) {
            std::cerr << "Erreur de poll" << std::endl;
            break;
        }
        for (size_t i = _pollFds.size(); i > 0; --i) {
            size_t idx = i - 1;
            
            if (_pollFds[idx].revents & POLLIN) {
                if (_pollFds[idx].fd == _serverSocket) {
                    handleNewConnection();
                } else {
                    handleClientMessage(idx);
                }
            }
        }
    }
}