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
}

bool Client::handleUserInput() {
    std::string line;
    if (!std::getline(std::cin, line))
        return false;
    return parseCommand(line);
}

bool Client::handleServerMessage() {
    Protocol::PacketHeader header;

    ssize_t headerSize = read(_fd, &header, sizeof(header));
    if (headerSize <= 0) {
        if (!_myUuid.empty() && !_myName.empty()) {
            client_event_logged_out(_myUuid.c_str(), _myName.c_str());
        } else {
            std::cout << "Déconnecté du serveur." << std::endl;
        }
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
                _myUuid = response->userUuid;
                _myName = _pendingUsername;
                client_event_logged_in(response->userUuid, _pendingUsername.c_str());
            } else {
                std::cout << "Erreur: Le serveur a refusé la connexion." << std::endl;
            }
            break;
        }
        case Protocol::OpCode::USERS_RES: {
            int nbUsers = header.bodyLength / sizeof(Protocol::UsersRes);
            Protocol::UsersRes* usersArray = reinterpret_cast<Protocol::UsersRes*>(bodyBuffer.data());
            for (int i = 0; i < nbUsers; ++i) {
                client_print_users(
                    usersArray[i].userUuid,
                    usersArray[i].userName,
                    usersArray[i].isLoggedIn
                );
            }
            break;
        }
        case Protocol::OpCode::NEW_MSG_EVT: {
            Protocol::NewMsgEvt* msg = reinterpret_cast<Protocol::NewMsgEvt*>(bodyBuffer.data());
            client_event_private_message_received(msg->senderUuid, msg->messageBody);
            break;
        }
        case Protocol::OpCode::USER_RES: {
            Protocol::UserRes* user = reinterpret_cast<Protocol::UserRes*>(bodyBuffer.data());
            client_print_user(user->userUuid, user->userName, user->isLoggedIn);
            break;
        }
        case Protocol::OpCode::MESSAGES_RES: {
            int nbMessages = header.bodyLength / sizeof(Protocol::MessagesRes);
            Protocol::MessagesRes* messagesArray = reinterpret_cast<Protocol::MessagesRes*>(bodyBuffer.data());
            for (int i = 0; i < nbMessages; ++i) {
                client_private_message_print_messages(
                    messagesArray[i].senderUuid,
                    messagesArray[i].timestamp,
                    messagesArray[i].messageBody
                );
            }
            break;
        }
        case Protocol::OpCode::SUBSCRIBE_RES: {
            Protocol::SubscribeRes* res = reinterpret_cast<Protocol::SubscribeRes*>(bodyBuffer.data());
            client_print_subscribed(res->userUuid, res->teamUuid);
            break;
        }
        case Protocol::OpCode::SUBSCRIBED_TEAMS_RES: {
            int nbTeams = header.bodyLength / sizeof(Protocol::SubscribedTeamsRes);
            Protocol::SubscribedTeamsRes* teamsArray = reinterpret_cast<Protocol::SubscribedTeamsRes*>(bodyBuffer.data());
            for (int i = 0; i < nbTeams; ++i) {
                client_print_teams(
                    teamsArray[i].teamUuid,
                    teamsArray[i].teamName,
                    teamsArray[i].teamDescription
                );
            }
            break;
        }
        case Protocol::OpCode::UNSUBSCRIBE_RES: {
            Protocol::UnsubscribeRes* res = reinterpret_cast<Protocol::UnsubscribeRes*>(bodyBuffer.data());
            client_print_unsubscribed(res->userUuid, res->teamUuid);
            break;
        }
        case Protocol::OpCode::TEAM_CREATED_EVT: {
            Protocol::TeamCreatedEvt* evt = reinterpret_cast<Protocol::TeamCreatedEvt*>(bodyBuffer.data());
            client_print_team_created(evt->teamUuid, evt->teamName, evt->teamDesc);
            break;
        }
        case Protocol::OpCode::CHANNEL_CREATED_EVT: {
            Protocol::ChannelCreatedEvt* evt = reinterpret_cast<Protocol::ChannelCreatedEvt*>(bodyBuffer.data());
            client_print_channel_created(evt->channelUuid, evt->channelName, evt->channelDesc);
            break;
        }
        case Protocol::OpCode::THREAD_CREATED_EVT: {
            Protocol::ThreadCreatedEvt* evt = reinterpret_cast<Protocol::ThreadCreatedEvt*>(bodyBuffer.data());
            client_print_thread_created(evt->threadUuid, evt->userUuid, evt->timestamp, evt->threadTitle, evt->threadBody);
            break;
        }
        case Protocol::OpCode::REPLY_CREATED_EVT: {
            Protocol::ReplyCreatedEvt* evt = reinterpret_cast<Protocol::ReplyCreatedEvt*>(bodyBuffer.data());
            if (_myUuid == evt->userUuid) {
                client_print_reply_created(evt->threadUuid, evt->userUuid, evt->timestamp, evt->replyBody);
            } else {
                client_event_thread_reply_received(evt->teamUuid, evt->threadUuid, evt->userUuid, evt->replyBody);
            }
            break;
        }
        case Protocol::OpCode::USER_LOGGED_IN_EVT: {
            Protocol::UserEvent* evt = reinterpret_cast<Protocol::UserEvent*>(bodyBuffer.data());
            client_event_logged_in(evt->userUuid, evt->userName);
            break;
        }
        case Protocol::OpCode::USER_LOGGED_OUT_EVT: {
            Protocol::UserEvent* evt = reinterpret_cast<Protocol::UserEvent*>(bodyBuffer.data());
            client_event_logged_out(evt->userUuid, evt->userName);
            break;
        }
        case Protocol::OpCode::LIST_TEAMS_RES: {
            int nb = header.bodyLength / sizeof(Protocol::ListTeamsRes);
            Protocol::ListTeamsRes* arr = reinterpret_cast<Protocol::ListTeamsRes*>(bodyBuffer.data());
            for (int i = 0; i < nb; ++i)
                client_print_teams(arr[i].teamUuid, arr[i].teamName, arr[i].teamDesc);
            break;
        }
        case Protocol::OpCode::LIST_CHANNELS_RES: {
            int nb = header.bodyLength / sizeof(Protocol::ListChannelsRes);
            Protocol::ListChannelsRes* arr = reinterpret_cast<Protocol::ListChannelsRes*>(bodyBuffer.data());
            for (int i = 0; i < nb; ++i)
                client_team_print_channels(arr[i].channelUuid, arr[i].channelName, arr[i].channelDesc);
            break;
        }
        case Protocol::OpCode::LIST_THREADS_RES: {
            int nb = header.bodyLength / sizeof(Protocol::ListThreadsRes);
            Protocol::ListThreadsRes* arr = reinterpret_cast<Protocol::ListThreadsRes*>(bodyBuffer.data());
            for (int i = 0; i < nb; ++i)
                client_channel_print_threads(arr[i].threadUuid, arr[i].authorUuid, arr[i].timestamp, arr[i].threadTitle, arr[i].threadBody);
            break;
        }
        case Protocol::OpCode::LIST_REPLIES_RES: {
            int nb = header.bodyLength / sizeof(Protocol::ListRepliesRes);
            Protocol::ListRepliesRes* arr = reinterpret_cast<Protocol::ListRepliesRes*>(bodyBuffer.data());
            for (int i = 0; i < nb; ++i)
                client_thread_print_replies(arr[i].threadUuid, arr[i].authorUuid, arr[i].timestamp, arr[i].replyBody);
            break;
        }
        case Protocol::OpCode::INFO_USER_RES: {
            Protocol::InfoUserRes* res = reinterpret_cast<Protocol::InfoUserRes*>(bodyBuffer.data());
            client_print_user(res->userUuid, res->userName, res->isLoggedIn);
            break;
        }
        case Protocol::OpCode::INFO_TEAM_RES: {
            Protocol::InfoTeamRes* res = reinterpret_cast<Protocol::InfoTeamRes*>(bodyBuffer.data());
            client_print_team(res->teamUuid, res->teamName, res->teamDesc);
            break;
        }
        case Protocol::OpCode::INFO_CHANNEL_RES: {
            Protocol::InfoChannelRes* res = reinterpret_cast<Protocol::InfoChannelRes*>(bodyBuffer.data());
            client_print_channel(res->channelUuid, res->channelName, res->channelDesc);
            break;
        }
        case Protocol::OpCode::INFO_THREAD_RES: {
            Protocol::InfoThreadRes* res = reinterpret_cast<Protocol::InfoThreadRes*>(bodyBuffer.data());
            client_print_thread(res->threadUuid, res->authorUuid, res->timestamp, res->threadTitle, res->threadBody);
            break;
        }
        case Protocol::OpCode::ERROR_RES: {
            Protocol::ErrorRes* err = reinterpret_cast<Protocol::ErrorRes*>(bodyBuffer.data());
            switch (err->errorType) {
                case Protocol::ErrorType::UNKNOWN_USER:
                    client_error_unknown_user(err->unknownUuid);
                    break;
                case Protocol::ErrorType::UNAUTHORIZED:
                    client_error_unauthorized();
                    break;
                case Protocol::ErrorType::ALREADY_EXIST:
                    client_error_already_exist();
                    break;
                case Protocol::ErrorType::UNKNOWN_TEAM:
                    client_error_unknown_team(err->unknownUuid);
                    break;
                case Protocol::ErrorType::UNKNOWN_CHANNEL:
                    client_error_unknown_channel(err->unknownUuid);
                    break;
                case Protocol::ErrorType::UNKNOWN_THREAD:
                    client_error_unknown_thread(err->unknownUuid);
                    break;
                default:
                    break;
            }
            break;
        }
        default:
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