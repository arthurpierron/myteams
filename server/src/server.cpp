/*
** EPITECH PROJECT, 2026
** My Teams - Server Implementation
*/

#include "server.hpp"
#include <iostream>
#include <unistd.h>
#include <sys/socket.h>

Server::Server(int port) : _port(port), _serverSocket(-1) {
    initCommandHandlers();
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
}

void Server::handleNewConnection() {
    sockaddr_in clientAddr{};
    socklen_t addrLen = sizeof(clientAddr);
    
    int newSocket = accept(_serverSocket, (struct sockaddr*)&clientAddr, &addrLen);
    if (newSocket < 0) {
        std::cout << "Erreur d'acceptation de connexion" << std::endl;
        return;
    }

    _pollFds.push_back({newSocket, POLLIN, 0});
}

void Server::disconnectClient(int clientFd) {
    if (_clientSessions.find(clientFd) != _clientSessions.end()) {
        std::string userUuid = _clientSessions[clientFd];
        
        User* user = _db.getUserByUuid(userUuid);
        if (user) user->isLoggedIn = false;
        
        server_event_user_logged_out(userUuid.c_str());
        _clientSessions.erase(clientFd);
    }
}

void Server::initCommandHandlers() {
    _commandHandlers[Protocol::OpCode::LOGIN_REQ] = &Server::handleLoginRequest;
    _commandHandlers[Protocol::OpCode::SEND_MSG_REQ] = &Server::handleSendMsgRequest;
    _commandHandlers[Protocol::OpCode::LOGOUT_REQ] = &Server::handleLogoutRequest;
    _commandHandlers[Protocol::OpCode::CREATE_THREAD_REQ] = &Server::handleCreateThreadReq;
}

void Server::handleClientMessage(size_t index) {
    int clientFd = _pollFds[index].fd;
    Protocol::PacketHeader header;
    
    ssize_t bytesRead = read(clientFd, &header, sizeof(header));

    if (bytesRead <= 0) {
        disconnectClient(clientFd);
        close(clientFd);
        _pollFds.erase(_pollFds.begin() + index);
        return;
    }

    auto it = _commandHandlers.find(header.command);
    if (it != _commandHandlers.end()) {
        (this->*(it->second))(clientFd, header);
    } else {
        handleUnknownCommand(clientFd, header);
    }
}

void Server::handleLoginRequest(int clientFd, const Protocol::PacketHeader& header) {
    Protocol::LoginReq loginReq;
    read(clientFd, &loginReq, header.bodyLength);

    std::string userName(loginReq.userName);
    User* user = _db.getUserByName(userName);
    
    if (user == nullptr) {
        user = _db.createUser(userName);
        server_event_user_created(user->uuid, user->name);
    }
    user->isLoggedIn = true;
    server_event_user_logged_in(user->uuid);
    _clientSessions[clientFd] = user->uuid;
    Protocol::LoginRes responsePayload(0, user->uuid);
    Protocol::PacketHeader responseHeader(Protocol::OpCode::LOGIN_RES, sizeof(responsePayload));
    write(clientFd, &responseHeader, sizeof(responseHeader));
    write(clientFd, &responsePayload, sizeof(responsePayload));
}

void Server::handleSendMsgRequest(int clientFd, const Protocol::PacketHeader& header) {
    Protocol::SendMsgReq msgReq;
    read(clientFd, &msgReq, header.bodyLength);
    if (_clientSessions.find(clientFd) == _clientSessions.end())
        return;
    std::string senderUuid = _clientSessions[clientFd];
    std::string targetUuid(msgReq.targetUuid);
    std::string messageBody(msgReq.messageBody);
    if (_db.getUserByUuid(targetUuid) == nullptr) {
        Protocol::ErrorRes errorPayload(Protocol::ErrorType::UNKNOWN_USER, targetUuid);
        Protocol::PacketHeader errorHeader(Protocol::OpCode::ERROR_RES, sizeof(errorPayload));
        
        write(clientFd, &errorHeader, sizeof(errorHeader));
        write(clientFd, &errorPayload, sizeof(errorPayload));
        return;
    }
    _db.createPrivateMessage(senderUuid, targetUuid, messageBody);
    server_event_private_message_sended(senderUuid.c_str(), targetUuid.c_str(), messageBody.c_str());
    int targetFd = -1;
    for (const auto& pair : _clientSessions) {
        if (pair.second == targetUuid) {
            targetFd = pair.first;
            break;
        }
    }
    if (targetFd != -1) {
        Protocol::NewMsgEvt evtPayload(senderUuid, messageBody);
        Protocol::PacketHeader evtHeader(Protocol::OpCode::NEW_MSG_EVT, sizeof(evtPayload));
        
        write(targetFd, &evtHeader, sizeof(evtHeader));
        write(targetFd, &evtPayload, sizeof(evtPayload));
    }

}

void Server::handleLogoutRequest(int clientFd, const Protocol::PacketHeader& header) {
    (void)header;
    disconnectClient(clientFd);
}

void Server::handleUnknownCommand(int clientFd, const Protocol::PacketHeader& header) {
    std::cout << "[ERREUR] Commande inconnue reçue : 0x" 
              << std::hex << static_cast<int>(header.command) << std::dec << std::endl;
              
    if (header.bodyLength > 0) {
        char trash[1024];
        read(clientFd, trash, header.bodyLength);
    }
}

void Server::run() {
    while (true) {
        if (poll(_pollFds.data(), _pollFds.size(), -1) < 0) {
            std::cout << "Erreur de poll" << std::endl;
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

void Server::broadcastToAll(const Protocol::PacketHeader& header, const void* payload) {
    for (const auto& pair : _clientSessions) {
        int targetFd = pair.first;
        write(targetFd, &header, sizeof(header));
        write(targetFd, payload, header.bodyLength);
    }
}

void Server::handleCreateThreadReq(int clientFd, const Protocol::PacketHeader& header) {
    Protocol::CreateThreadReq req;
    read(clientFd, &req, header.bodyLength);

    if (_clientSessions.find(clientFd) == _clientSessions.end()) return;
    std::string userUuid = _clientSessions[clientFd];
    std::string targetTeam(req.teamUuid);
    
    if (!_db.isUserSubscribed(userUuid, targetTeam)) {
        Protocol::ErrorRes errorPayload(Protocol::ErrorType::UNAUTHORIZED, userUuid);
        Protocol::PacketHeader errorHeader(Protocol::OpCode::ERROR_RES, sizeof(errorPayload));
        write(clientFd, &errorHeader, sizeof(errorHeader));
        write(clientFd, &errorPayload, sizeof(errorPayload));
        return;
    }

    Thread* newThread = _db.createThread(
        req.channelUuid, 
        userUuid, 
        req.threadTitle, 
        req.threadBody
    );

    if (newThread == nullptr) return;

    server_event_thread_created(
        req.channelUuid, 
        newThread->uuid, 
        userUuid.c_str(), 
        newThread->title, 
        newThread->body
    );

    Protocol::ThreadCreatedEvt evtPayload;
    std::strncpy(evtPayload.threadUuid, newThread->uuid, Protocol::UUID_LENGTH - 1);
    std::strncpy(evtPayload.userUuid, userUuid.c_str(), Protocol::UUID_LENGTH - 1);
    evtPayload.timestamp = newThread->timestamp;
    std::strncpy(evtPayload.threadTitle, newThread->title, Protocol::MAX_NAME_LENGTH - 1);
    std::strncpy(evtPayload.threadBody, newThread->body, Protocol::MAX_BODY_LENGTH - 1);

    Protocol::PacketHeader evtHeader(Protocol::OpCode::THREAD_CREATED_EVT, sizeof(evtPayload));
    broadcastToAll(evtHeader, &evtPayload);
}