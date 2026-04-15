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

        Protocol::UserEvent evtPayload;
        std::strncpy(evtPayload.userUuid, userUuid.c_str(), Protocol::UUID_LENGTH - 1);
        if (user) {
            user->isLoggedIn = false;
            std::strncpy(evtPayload.userName, user->name, Protocol::MAX_NAME_LENGTH - 1);
        }
        server_event_user_logged_out(userUuid.c_str());
        _clientSessions.erase(clientFd);
        Protocol::PacketHeader evtHeader(Protocol::OpCode::USER_LOGGED_OUT_EVT, sizeof(evtPayload));
        broadcastToAll(evtHeader, &evtPayload);
    }
}
void Server::initCommandHandlers() {
    _commandHandlers[Protocol::OpCode::LOGIN_REQ] = &Server::handleLoginRequest;
    _commandHandlers[Protocol::OpCode::SEND_MSG_REQ] = &Server::handleSendMsgRequest;
    _commandHandlers[Protocol::OpCode::LOGOUT_REQ] = &Server::handleLogoutRequest;
    _commandHandlers[Protocol::OpCode::CREATE_THREAD_REQ] = &Server::handleCreateThreadReq;
    _commandHandlers[Protocol::OpCode::SUBSCRIBE_REQ] = &Server::handleSubscribeReq;
    _commandHandlers[Protocol::OpCode::UNSUBSCRIBE_REQ] = &Server::handleUnsubscribeReq;
    _commandHandlers[Protocol::OpCode::CREATE_TEAM_REQ] = &Server::handleCreateTeamReq;
    _commandHandlers[Protocol::OpCode::CREATE_CHANNEL_REQ] = &Server::handleCreateChannelReq;
    _commandHandlers[Protocol::OpCode::CREATE_REPLY_REQ] = &Server::handleCreateReplyReq;
    _commandHandlers[Protocol::OpCode::USERS_REQ] = &Server::handleUsersReq;
    _commandHandlers[Protocol::OpCode::USER_REQ] = &Server::handleUserReq;
    _commandHandlers[Protocol::OpCode::SUBSCRIBED_REQ] = &Server::handleSubscribedReq;
    _commandHandlers[Protocol::OpCode::MESSAGES_REQ] = &Server::handleMessagesReq;
    _commandHandlers[Protocol::OpCode::LIST_REQ] = &Server::handleListReq;
    _commandHandlers[Protocol::OpCode::INFO_REQ] = &Server::handleInfoReq;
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
    Protocol::LoginRes responsePayload(1, user->uuid);
    Protocol::PacketHeader responseHeader(Protocol::OpCode::LOGIN_RES, sizeof(responsePayload));
    write(clientFd, &responseHeader, sizeof(responseHeader));
    write(clientFd, &responsePayload, sizeof(responsePayload));
    Protocol::UserEvent evtPayload;
    std::strncpy(evtPayload.userUuid, user->uuid, Protocol::UUID_LENGTH - 1);
    std::strncpy(evtPayload.userName, user->name, Protocol::MAX_NAME_LENGTH - 1);
    Protocol::PacketHeader evtHeader(Protocol::OpCode::USER_LOGGED_IN_EVT, sizeof(evtPayload));
    broadcastToAll(evtHeader, &evtPayload, clientFd);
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

void Server::broadcastToAll(const Protocol::PacketHeader& header, const void* payload, int excludeFd) {
    for (const auto& pair : _clientSessions) {
        if (pair.first != excludeFd) {
            int targetFd = pair.first;
            write(targetFd, &header, sizeof(header));
            write(targetFd, payload, header.bodyLength);
        }
    }
}

void Server::broadcastToTeam(const std::string& teamUuid, const Protocol::PacketHeader& header, const void* payload, int excludeFd) {
    for (const auto& pair : _clientSessions) {
        if (pair.first != excludeFd && _db.isUserSubscribed(pair.second, teamUuid)) {
            int targetFd = pair.first;
            write(targetFd, &header, sizeof(header));
            write(targetFd, payload, header.bodyLength);
        }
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

void Server::handleSubscribeReq(int clientFd, const Protocol::PacketHeader& header) {
    Protocol::SubscribeReq req;
    read(clientFd, &req, header.bodyLength);
    if (_clientSessions.find(clientFd) == _clientSessions.end()) return;
    std::string userUuid = _clientSessions[clientFd];
    std::string targetTeam(req.teamUuid);
    if (_db.getTeamByUuid(targetTeam) == nullptr) {
        Protocol::ErrorRes errorPayload(Protocol::ErrorType::UNKNOWN_TEAM, targetTeam);
        Protocol::PacketHeader errorHeader(Protocol::OpCode::ERROR_RES, sizeof(errorPayload));
        write(clientFd, &errorHeader, sizeof(errorHeader));
        write(clientFd, &errorPayload, sizeof(errorPayload));
        return;
    }
    if (_db.subscribeUserToTeam(userUuid, targetTeam)) {
        server_event_user_subscribed(targetTeam.c_str(), userUuid.c_str());
        Protocol::SubscribeRes resPayload(userUuid, targetTeam);
        Protocol::PacketHeader resHeader(Protocol::OpCode::SUBSCRIBE_RES, sizeof(resPayload));
        
        write(clientFd, &resHeader, sizeof(resHeader));
        write(clientFd, &resPayload, sizeof(resPayload));
    }
}

void Server::handleUnsubscribeReq(int clientFd, const Protocol::PacketHeader& header) {
    Protocol::UnsubscribeReq req;
    read(clientFd, &req, header.bodyLength);

    if (_clientSessions.find(clientFd) == _clientSessions.end())
        return;
    std::string userUuid = _clientSessions[clientFd];
    std::string targetTeam(req.teamUuid);
    if (_db.getTeamByUuid(targetTeam) == nullptr) {
        Protocol::ErrorRes errorPayload(Protocol::ErrorType::UNKNOWN_TEAM, targetTeam);
        Protocol::PacketHeader errorHeader(Protocol::OpCode::ERROR_RES, sizeof(errorPayload));
        write(clientFd, &errorHeader, sizeof(errorHeader));
        write(clientFd, &errorPayload, sizeof(errorPayload));
        return;
    }
    if (_db.unsubscribeUserFromTeam(userUuid, targetTeam)) {
        server_event_user_unsubscribed(targetTeam.c_str(), userUuid.c_str());
        Protocol::UnsubscribeRes resPayload;
        std::strncpy(resPayload.userUuid, userUuid.c_str(), Protocol::UUID_LENGTH - 1);
        std::strncpy(resPayload.teamUuid, targetTeam.c_str(), Protocol::UUID_LENGTH - 1);
        Protocol::PacketHeader resHeader(Protocol::OpCode::UNSUBSCRIBE_RES, sizeof(resPayload));
        write(clientFd, &resHeader, sizeof(resHeader));
        write(clientFd, &resPayload, sizeof(resPayload));
    }
}

void Server::handleCreateTeamReq(int clientFd, const Protocol::PacketHeader& header) {
    Protocol::CreateTeamReq req;
    read(clientFd, &req, header.bodyLength);

    if (_clientSessions.find(clientFd) == _clientSessions.end())
        return;
    std::string userUuid = _clientSessions[clientFd];
    Team* newTeam = _db.createTeam(req.teamName, req.teamDesc);
    if (!newTeam)
        return;
    server_event_team_created(newTeam->uuid, newTeam->name, userUuid.c_str());
    Protocol::TeamCreatedEvt evtPayload;
    std::strncpy(evtPayload.teamUuid, newTeam->uuid, Protocol::UUID_LENGTH - 1);
    std::strncpy(evtPayload.teamName, newTeam->name, Protocol::MAX_NAME_LENGTH - 1);
    std::strncpy(evtPayload.teamDesc, newTeam->description, Protocol::MAX_DESCRIPTION_LENGTH - 1);
    Protocol::PacketHeader evtHeader(Protocol::OpCode::TEAM_CREATED_EVT, sizeof(evtPayload));
    broadcastToAll(evtHeader, &evtPayload);
}

void Server::handleCreateChannelReq(int clientFd, const Protocol::PacketHeader& header) {
    Protocol::CreateChannelReq req;
    read(clientFd, &req, header.bodyLength);

    if (_clientSessions.find(clientFd) == _clientSessions.end())
        return;
    std::string userUuid = _clientSessions[clientFd];
    std::string targetTeam(req.teamUuid);

    if (_db.getTeamByUuid(targetTeam) == nullptr) {
        Protocol::ErrorRes errorPayload(Protocol::ErrorType::UNKNOWN_TEAM, targetTeam);
        Protocol::PacketHeader errorHeader(Protocol::OpCode::ERROR_RES, sizeof(errorPayload));
        write(clientFd, &errorHeader, sizeof(errorHeader));
        write(clientFd, &errorPayload, sizeof(errorPayload));
        return;
    }
    if (!_db.isUserSubscribed(userUuid, targetTeam)) {
        Protocol::ErrorRes errorPayload(Protocol::ErrorType::UNAUTHORIZED, userUuid);
        Protocol::PacketHeader errorHeader(Protocol::OpCode::ERROR_RES, sizeof(errorPayload));
        write(clientFd, &errorHeader, sizeof(errorHeader));
        write(clientFd, &errorPayload, sizeof(errorPayload));
        return;
    }

    Channel* newChannel = _db.createChannel(targetTeam, req.channelName, req.channelDesc);
    if (!newChannel)
        return;
    server_event_channel_created(targetTeam.c_str(), newChannel->uuid, newChannel->name);
    Protocol::ChannelCreatedEvt evtPayload;
    std::strncpy(evtPayload.channelUuid, newChannel->uuid, Protocol::UUID_LENGTH - 1);
    std::strncpy(evtPayload.channelName, newChannel->name, Protocol::MAX_NAME_LENGTH - 1);
    std::strncpy(evtPayload.channelDesc, newChannel->description, Protocol::MAX_DESCRIPTION_LENGTH - 1);

    Protocol::PacketHeader evtHeader(Protocol::OpCode::CHANNEL_CREATED_EVT, sizeof(evtPayload));
    broadcastToAll(evtHeader, &evtPayload);
}

void Server::handleCreateReplyReq(int clientFd, const Protocol::PacketHeader& header) {
    Protocol::CreateReplyReq req;
    read(clientFd, &req, header.bodyLength);

    if (_clientSessions.find(clientFd) == _clientSessions.end())
        return;
    std::string userUuid = _clientSessions[clientFd];
    std::string targetTeam(req.teamUuid);
    std::string targetThread(req.threadUuid);
    if (_db.getThreadByUuid(targetThread) == nullptr) {
        Protocol::ErrorRes errorPayload(Protocol::ErrorType::UNKNOWN_THREAD, targetThread);
        Protocol::PacketHeader errorHeader(Protocol::OpCode::ERROR_RES, sizeof(errorPayload));
        write(clientFd, &errorHeader, sizeof(errorHeader));
        write(clientFd, &errorPayload, sizeof(errorPayload));
        return;
    }
    if (!_db.isUserSubscribed(userUuid, targetTeam)) {
        Protocol::ErrorRes errorPayload(Protocol::ErrorType::UNAUTHORIZED, userUuid);
        Protocol::PacketHeader errorHeader(Protocol::OpCode::ERROR_RES, sizeof(errorPayload));
        write(clientFd, &errorHeader, sizeof(errorHeader));
        write(clientFd, &errorPayload, sizeof(errorPayload));
        return;
    }
    Reply* newReply = _db.createReply(targetThread, userUuid, req.replyBody);
    if (!newReply)
        return;
    server_event_reply_created(targetThread.c_str(), userUuid.c_str(), newReply->body);
    Protocol::ReplyCreatedEvt evtPayload;
    std::strncpy(evtPayload.teamUuid, targetTeam.c_str(), Protocol::UUID_LENGTH - 1);
    std::strncpy(evtPayload.threadUuid, targetThread.c_str(), Protocol::UUID_LENGTH - 1);
    std::strncpy(evtPayload.userUuid, userUuid.c_str(), Protocol::UUID_LENGTH - 1);
    std::strncpy(evtPayload.replyBody, newReply->body, Protocol::MAX_BODY_LENGTH - 1);
    evtPayload.timestamp = newReply->timestamp;
    Protocol::PacketHeader evtHeader(Protocol::OpCode::REPLY_CREATED_EVT, sizeof(evtPayload));
    write(clientFd, &evtHeader, sizeof(evtHeader));
    write(clientFd, &evtPayload, sizeof(evtPayload));
    broadcastToTeam(targetTeam, evtHeader, &evtPayload, clientFd);
}

void Server::handleUsersReq(int clientFd, const Protocol::PacketHeader& header) {
    (void)header;
    if (_clientSessions.find(clientFd) == _clientSessions.end())
        return;
    const std::vector<User>& allUsers = _db.getUsers();
    for (const auto& user : allUsers) {
        Protocol::UsersRes resPayload(user.uuid, user.name, user.isLoggedIn ? 1 : 0);
        Protocol::PacketHeader resHeader(Protocol::OpCode::USERS_RES, sizeof(resPayload));
        write(clientFd, &resHeader, sizeof(resHeader));
        write(clientFd, &resPayload, sizeof(resPayload));
    }
}

void Server::handleUserReq(int clientFd, const Protocol::PacketHeader& header) {
    Protocol::UserReq req;
    read(clientFd, &req, header.bodyLength);
    if (_clientSessions.find(clientFd) == _clientSessions.end())
        return;

    std::string targetUuid(req.userUuid);
    User* targetUser = _db.getUserByUuid(targetUuid);
    if (targetUser == nullptr) {
        Protocol::ErrorRes errorPayload(Protocol::ErrorType::UNKNOWN_USER, targetUuid);
        Protocol::PacketHeader errorHeader(Protocol::OpCode::ERROR_RES, sizeof(errorPayload));
        
        write(clientFd, &errorHeader, sizeof(errorHeader));
        write(clientFd, &errorPayload, sizeof(errorPayload));
        return;
    }
    Protocol::UserRes resPayload(targetUser->uuid, targetUser->name, targetUser->isLoggedIn ? 1 : 0);
    Protocol::PacketHeader resHeader(Protocol::OpCode::USER_RES, sizeof(resPayload));
    write(clientFd, &resHeader, sizeof(resHeader));
    write(clientFd, &resPayload, sizeof(resPayload));
}

void Server::handleSubscribedReq(int clientFd, const Protocol::PacketHeader& header) {
    Protocol::SubscribedReq req;
    read(clientFd, &req, header.bodyLength);

    if (_clientSessions.find(clientFd) == _clientSessions.end())
        return;
    std::string userUuid = _clientSessions[clientFd];
    std::string targetTeam(req.teamUuid);
    if (targetTeam.empty()) {
        std::vector<Team*> myTeams = _db.getTeamsForUser(userUuid);
        
        for (const Team* team : myTeams) {
            Protocol::SubscribedTeamsRes resPayload(team->uuid, team->name, team->description);
            Protocol::PacketHeader resHeader(Protocol::OpCode::SUBSCRIBED_TEAMS_RES, sizeof(resPayload));
            
            write(clientFd, &resHeader, sizeof(resHeader));
            write(clientFd, &resPayload, sizeof(resPayload));
        }
        return;
    }
    if (_db.getTeamByUuid(targetTeam) == nullptr) {
        Protocol::ErrorRes errorPayload(Protocol::ErrorType::UNKNOWN_TEAM, targetTeam);
        Protocol::PacketHeader errorHeader(Protocol::OpCode::ERROR_RES, sizeof(errorPayload));
        write(clientFd, &errorHeader, sizeof(errorHeader));
        write(clientFd, &errorPayload, sizeof(errorPayload));
        return;
    }
    std::vector<User*> teamUsers = _db.getUsersInTeam(targetTeam);
    for (const User* user : teamUsers) {
        Protocol::UsersRes resPayload(user->uuid, user->name, user->isLoggedIn ? 1 : 0);
        Protocol::PacketHeader resHeader(Protocol::OpCode::USERS_RES, sizeof(resPayload));
        write(clientFd, &resHeader, sizeof(resHeader));
        write(clientFd, &resPayload, sizeof(resPayload));
    }
}

void Server::handleMessagesReq(int clientFd, const Protocol::PacketHeader& header) {
    Protocol::MessagesReq req;
    read(clientFd, &req, header.bodyLength);

    if (_clientSessions.find(clientFd) == _clientSessions.end())
        return;
    std::string userUuid = _clientSessions[clientFd];
    std::string targetUuid(req.targetUuid);
    if (_db.getUserByUuid(targetUuid) == nullptr) {
        Protocol::ErrorRes errorPayload(Protocol::ErrorType::UNKNOWN_USER, targetUuid);
        Protocol::PacketHeader errorHeader(Protocol::OpCode::ERROR_RES, sizeof(errorPayload));
        write(clientFd, &errorHeader, sizeof(errorHeader));
        write(clientFd, &errorPayload, sizeof(errorPayload));
        return;
    }
    std::vector<PrivateMessage> history = _db.getPrivateMessagesBetween(userUuid, targetUuid);
    for (const auto& msg : history) {
        Protocol::MessagesRes resPayload(msg.senderUuid, msg.timestamp, msg.body);
        Protocol::PacketHeader resHeader(Protocol::OpCode::MESSAGES_RES, sizeof(resPayload));
        write(clientFd, &resHeader, sizeof(resHeader));
        write(clientFd, &resPayload, sizeof(resPayload));
    }
}

void Server::handleListReq(int clientFd, const Protocol::PacketHeader& header) {
    Protocol::ListReq req;
    read(clientFd, &req, header.bodyLength);

    if (_clientSessions.find(clientFd) == _clientSessions.end())
        return;
    std::string team(req.teamUuid);
    std::string channel(req.channelUuid);
    std::string thread(req.threadUuid);

    if (!thread.empty()) {
        if (_db.getThreadByUuid(thread) == nullptr) {
            Protocol::ErrorRes err(Protocol::ErrorType::UNKNOWN_THREAD, thread);
            Protocol::PacketHeader errHdr(Protocol::OpCode::ERROR_RES, sizeof(err));
            write(clientFd, &errHdr, sizeof(errHdr)); write(clientFd, &err, sizeof(err));
            return;
        }
        auto replies = _db.getRepliesByThread(thread);
        for (const auto& rep : replies) {
            Protocol::ListRepliesRes res;
            std::strncpy(res.threadUuid, rep.threadUuid, Protocol::UUID_LENGTH - 1);
            std::strncpy(res.authorUuid, rep.authorUuid, Protocol::UUID_LENGTH - 1);
            res.timestamp = rep.timestamp;
            std::strncpy(res.replyBody, rep.body, Protocol::MAX_BODY_LENGTH - 1);
            Protocol::PacketHeader resHdr(Protocol::OpCode::LIST_REPLIES_RES, sizeof(res));
            write(clientFd, &resHdr, sizeof(resHdr)); write(clientFd, &res, sizeof(res));
        }
    }
    else if (!channel.empty()) {
        if (_db.getChannelByUuid(channel) == nullptr) {
            Protocol::ErrorRes err(Protocol::ErrorType::UNKNOWN_CHANNEL, channel);
            Protocol::PacketHeader errHdr(Protocol::OpCode::ERROR_RES, sizeof(err));
            write(clientFd, &errHdr, sizeof(errHdr)); 
            write(clientFd, &err, sizeof(err));
            return;
        }
        auto threads = _db.getThreadsByChannel(channel);
        for (const auto& th : threads) {
            Protocol::ListThreadsRes res;
            std::strncpy(res.threadUuid, th.uuid, Protocol::UUID_LENGTH - 1);
            std::strncpy(res.authorUuid, th.authorUuid, Protocol::UUID_LENGTH - 1);
            res.timestamp = th.timestamp;
            std::strncpy(res.threadTitle, th.title, Protocol::MAX_NAME_LENGTH - 1);
            std::strncpy(res.threadBody, th.body, Protocol::MAX_BODY_LENGTH - 1);
            Protocol::PacketHeader resHdr(Protocol::OpCode::LIST_THREADS_RES, sizeof(res));
            write(clientFd, &resHdr, sizeof(resHdr)); write(clientFd, &res, sizeof(res));
        }
    }
    else if (!team.empty()) {
        if (_db.getTeamByUuid(team) == nullptr) {
            Protocol::ErrorRes err(Protocol::ErrorType::UNKNOWN_TEAM, team);
            Protocol::PacketHeader errHdr(Protocol::OpCode::ERROR_RES, sizeof(err));
            write(clientFd, &errHdr, sizeof(errHdr)); write(clientFd, &err, sizeof(err));
            return;
        }
        auto channels = _db.getChannelsByTeam(team);
        for (const auto& ch : channels) {
            Protocol::ListChannelsRes res;
            std::strncpy(res.channelUuid, ch.uuid, Protocol::UUID_LENGTH - 1);
            std::strncpy(res.channelName, ch.name, Protocol::MAX_NAME_LENGTH - 1);
            std::strncpy(res.channelDesc, ch.description, Protocol::MAX_DESCRIPTION_LENGTH - 1);
            Protocol::PacketHeader resHdr(Protocol::OpCode::LIST_CHANNELS_RES, sizeof(res));
            write(clientFd, &resHdr, sizeof(resHdr)); write(clientFd, &res, sizeof(res));
        }
    }
    else {
        auto teams = _db.getTeams();
        for (const auto& t : teams) {
            Protocol::ListTeamsRes res;
            std::strncpy(res.teamUuid, t.uuid, Protocol::UUID_LENGTH - 1);
            std::strncpy(res.teamName, t.name, Protocol::MAX_NAME_LENGTH - 1);
            std::strncpy(res.teamDesc, t.description, Protocol::MAX_DESCRIPTION_LENGTH - 1);
            Protocol::PacketHeader resHdr(Protocol::OpCode::LIST_TEAMS_RES, sizeof(res));
            write(clientFd, &resHdr, sizeof(resHdr)); write(clientFd, &res, sizeof(res));
        }
    }
}

void Server::handleInfoReq(int clientFd, const Protocol::PacketHeader& header) {
    Protocol::InfoReq req;
    read(clientFd, &req, header.bodyLength);

    if (_clientSessions.find(clientFd) == _clientSessions.end())
        return;
    std::string userUuid = _clientSessions[clientFd];
    std::string team(req.teamUuid);
    std::string channel(req.channelUuid);
    std::string thread(req.threadUuid);
    if (!thread.empty()) {
        Thread* th = _db.getThreadByUuid(thread);
        if (!th) {
            Protocol::ErrorRes err(Protocol::ErrorType::UNKNOWN_THREAD, thread);
            Protocol::PacketHeader errHdr(Protocol::OpCode::ERROR_RES, sizeof(err));
            write(clientFd, &errHdr, sizeof(errHdr)); write(clientFd, &err, sizeof(err));
            return;
        }
        
        Protocol::InfoThreadRes res;
        std::strncpy(res.threadUuid, th->uuid, Protocol::UUID_LENGTH - 1);
        std::strncpy(res.authorUuid, th->authorUuid, Protocol::UUID_LENGTH - 1);
        res.timestamp = th->timestamp;
        std::strncpy(res.threadTitle, th->title, Protocol::MAX_NAME_LENGTH - 1);
        std::strncpy(res.threadBody, th->body, Protocol::MAX_BODY_LENGTH - 1);
        
        Protocol::PacketHeader resHdr(Protocol::OpCode::INFO_THREAD_RES, sizeof(res));
        write(clientFd, &resHdr, sizeof(resHdr)); write(clientFd, &res, sizeof(res));
    }
    else if (!channel.empty()) {
        Channel* ch = _db.getChannelByUuid(channel);
        if (!ch) {
            Protocol::ErrorRes err(Protocol::ErrorType::UNKNOWN_CHANNEL, channel);
            Protocol::PacketHeader errHdr(Protocol::OpCode::ERROR_RES, sizeof(err));
            write(clientFd, &errHdr, sizeof(errHdr)); write(clientFd, &err, sizeof(err));
            return;
        }
        Protocol::InfoChannelRes res;
        std::strncpy(res.channelUuid, ch->uuid, Protocol::UUID_LENGTH - 1);
        std::strncpy(res.channelName, ch->name, Protocol::MAX_NAME_LENGTH - 1);
        std::strncpy(res.channelDesc, ch->description, Protocol::MAX_DESCRIPTION_LENGTH - 1);
        
        Protocol::PacketHeader resHdr(Protocol::OpCode::INFO_CHANNEL_RES, sizeof(res));
        write(clientFd, &resHdr, sizeof(resHdr)); write(clientFd, &res, sizeof(res));
    }
    else if (!team.empty()) {
        Team* t = _db.getTeamByUuid(team);
        if (!t) {
            Protocol::ErrorRes err(Protocol::ErrorType::UNKNOWN_TEAM, team);
            Protocol::PacketHeader errHdr(Protocol::OpCode::ERROR_RES, sizeof(err));
            write(clientFd, &errHdr, sizeof(errHdr)); write(clientFd, &err, sizeof(err));
            return;
        }   
        Protocol::InfoTeamRes res;
        std::strncpy(res.teamUuid, t->uuid, Protocol::UUID_LENGTH - 1);
        std::strncpy(res.teamName, t->name, Protocol::MAX_NAME_LENGTH - 1);
        std::strncpy(res.teamDesc, t->description, Protocol::MAX_DESCRIPTION_LENGTH - 1);
        
        Protocol::PacketHeader resHdr(Protocol::OpCode::INFO_TEAM_RES, sizeof(res));
        write(clientFd, &resHdr, sizeof(resHdr)); write(clientFd, &res, sizeof(res));
    }
    else {
        User* u = _db.getUserByUuid(userUuid);
        if (!u)
            return;
        Protocol::InfoUserRes res;
        std::strncpy(res.userUuid, u->uuid, Protocol::UUID_LENGTH - 1);
        std::strncpy(res.userName, u->name, Protocol::MAX_NAME_LENGTH - 1);
        res.isLoggedIn = u->isLoggedIn ? 1 : 0;
        
        Protocol::PacketHeader resHdr(Protocol::OpCode::INFO_USER_RES, sizeof(res));
        write(clientFd, &resHdr, sizeof(resHdr)); write(clientFd, &res, sizeof(res));
    }
}