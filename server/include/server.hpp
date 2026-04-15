/*
** EPITECH PROJECT, 2026
** My Teams - Server Header
*/

#pragma once

#include <vector>
#include <string>
#include <poll.h>
#include <map>
#include <netinet/in.h>
#include "protocol.hpp"
#include "database.hpp"

extern "C" {
    #include "logging_server.h"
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
    std::map<int, std::string> _clientSessions;
    using CommandHandler = void (Server::*)(int, const Protocol::PacketHeader&);
    std::map<Protocol::OpCode, CommandHandler> _commandHandlers;

    void initCommandHandlers();
    void setupSocket();
    void handleNewConnection();
    void handleClientMessage(size_t index);

    void handleLoginRequest(int clientFd, const Protocol::PacketHeader& header);
    void handleSendMsgRequest(int clientFd, const Protocol::PacketHeader& header);
    void handleLogoutRequest(int clientFd, const Protocol::PacketHeader& header);
    void handleUnknownCommand(int clientFd, const Protocol::PacketHeader& header);
    void broadcastToAll(const Protocol::PacketHeader& header, const void* payload, int excludeFd = -1);
    void broadcastToTeam(const std::string& teamUuid, const Protocol::PacketHeader& header, const void* payload, int excludeFd = -1);
    void handleCreateThreadReq(int clientFd, const Protocol::PacketHeader& header);
    void handleSubscribeReq(int clientFd, const Protocol::PacketHeader& header);
    void handleUnsubscribeReq(int clientFd, const Protocol::PacketHeader& header);
    void handleCreateTeamReq(int clientFd, const Protocol::PacketHeader& header);
    void handleCreateChannelReq(int clientFd, const Protocol::PacketHeader& header);
    void handleCreateReplyReq(int clientFd, const Protocol::PacketHeader& header);
    void handleUsersReq(int clientFd, const Protocol::PacketHeader& header);
    void handleUserReq(int clientFd, const Protocol::PacketHeader& header);
    void handleSubscribedReq(int clientFd, const Protocol::PacketHeader& header);
    void handleMessagesReq(int clientFd, const Protocol::PacketHeader& header);
    void handleListReq(int clientFd, const Protocol::PacketHeader& header);
    void handleInfoReq(int clientFd, const Protocol::PacketHeader& header);
    void disconnectClient(int clientFd);
};