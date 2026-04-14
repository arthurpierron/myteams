/*
** EPITECH PROJECT, 2026
** My Teams - Server Header
*/

#pragma once

#include <vector>
#include <string>
#include <poll.h>
#include <netinet/in.h>
#include "protocol.hpp"
#include "database.hpp"

extern "C" {
}

class Server {
public:
    Server(int port);
    ~Server();

    void run();

private:
    int _port;
    int _serverSocket;
    std::vector<pollfd> _pollFds;

    Database _db;

    void setupSocket();
    void handleNewConnection();
    void handleClientMessage(size_t index);

    void handleLoginRequest(int clientFd, const Protocol::PacketHeader& header);
    void handleSendMsgRequest(int clientFd, const Protocol::PacketHeader& header);
    void handleLogoutRequest(int clientFd, const Protocol::PacketHeader& header);
    void handleUnknownCommand(int clientFd, const Protocol::PacketHeader& header);
};