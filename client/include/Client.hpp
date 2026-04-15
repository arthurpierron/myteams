/*
** EPITECH PROJECT, 2025
** G-NWP-400-LIL-4-1-myteams-15
** File description:
** Client.hpp
*/

#ifndef CLIENT_HPP_
#define CLIENT_HPP_

#include <string>
#include <vector>
#include <poll.h>
#include <netinet/in.h>
#include "../../include/protocol.hpp"

extern "C" {
    #include "../../libs/myteams/logging_client.h"
}

class Client {
    public:
        Client(const std::string &ip, int port);
        ~Client();

        void run();

    private:
        void connectToServer();
        bool handleUserInput();
        bool handleServerMessage();
        bool parseCommand(const std::string& input);
        void sendPacket(Protocol::OpCode code, const void* data, uint16_t size);

        std::string _ip;
        int _port;
        int _fd;
        struct pollfd _fds[2];
        bool _running;
        std::string _pendingUsername;
        std::string _myName;
        std::string _myUuid;

        std::string _useTeamUuid;
        std::string _useChannelUuid;
        std::string _useThreadUuid;
};

#endif