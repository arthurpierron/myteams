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

bool Client::parseCommand(const std::string& input) {
    if (input.empty()) return true;

    if (input.find("/login") == 0) {
        size_t startQuote = input.find('"');
        size_t endQuote = input.rfind('"');
        if (startQuote != std::string::npos && endQuote != std::string::npos && startQuote != endQuote) {
            std::string pseudo = input.substr(startQuote + 1, endQuote - startQuote - 1);
            Protocol::LoginReq req(pseudo);
            _pendingUsername = pseudo;
            sendPacket(Protocol::OpCode::LOGIN_REQ, &req, sizeof(req));
        } else {
            std::cout << "Syntaxe incorrecte. Essayez : /login \"votre_pseudo\"" << std::endl;
        }
        return true;
    } else if (input == "/logout") {
        sendPacket(Protocol::OpCode::LOGOUT_REQ, nullptr, 0);
        if (!_myUuid.empty() && !_myName.empty()) {
            client_event_logged_out(_myUuid.c_str(), _myName.c_str());
        }
        return false; 
    } else if (input == "/users") {
        sendPacket(Protocol::OpCode::USERS_REQ, nullptr, 0);
        return true;
    } else if (input.find("/send") == 0) {
        size_t firstQuote = input.find('"');
        size_t secondQuote = (firstQuote != std::string::npos) ? input.find('"', firstQuote + 1) : std::string::npos;
        size_t thirdQuote = (secondQuote != std::string::npos) ? input.find('"', secondQuote + 1) : std::string::npos;
        size_t fourthQuote = (thirdQuote != std::string::npos) ? input.find('"', thirdQuote + 1) : std::string::npos;

        if (firstQuote != std::string::npos && secondQuote != std::string::npos && 
            thirdQuote != std::string::npos && fourthQuote != std::string::npos) {
            
            std::string targetUuid = input.substr(firstQuote + 1, secondQuote - firstQuote - 1);
            std::string messageBody = input.substr(thirdQuote + 1, fourthQuote - thirdQuote - 1);

            Protocol::SendMsgReq req(targetUuid, messageBody);

            sendPacket(Protocol::OpCode::SEND_MSG_REQ, &req, sizeof(req));
        } else {
            std::cout << "Syntaxe incorrecte. Essayez : /send \"user_uuid\" \"votre_message\"" << std::endl;
        }
        return true;
    } else if (input == "/help") {
        std::cout << "Available commands:\n"
                  << "  /help : show help\n"
                  << "  /login [\"user_name\"] : set the user_name used by client\n"
                  << "  /logout : disconnect the client from the server\n"
                  << "  /users : get the list of all users that exist on the domain\n"
                  << "  /user [\"user_uuid\"] : get details about the requested user\n"
                  << "  /send [\"user_uuid\"] [\"message_body\"] : send a message to specific user\n"
                  << "  /messages [\"user_uuid\"] : list all messages exchanged with the specified user\n"
                  << "  /subscribe [\"team_uuid\"] : subscribe to the events of a team and its sub directories (enable reception of all events from a team)\n"
                  << "  /subscribed ?[\"team_uuid\"] : list all subscribed teams or list all users subscribed to a team\n"
                  << "  /unsubscribe [\"team_uuid\"] : unsubscribe from a team\n"
                  << "  /use ?[\"team_uuid\"] ?[\"channel_uuid\"] ?[\"thread_uuid\"] : Sets the command context to a team/channel/thread\n"
                  << "  /create : based on the context, create the sub resource\n"
                  << "  /list : based on the context, list all the sub resources\n"
                  << "  /info : based on the context, display details of the current resource\n"
                  << std::endl;
        return true;
    } else if (input.find("/user ") == 0) {
        size_t firstQuote = input.find('"');
        size_t secondQuote = (firstQuote != std::string::npos) ? input.find('"', firstQuote + 1) : std::string::npos;

        if (firstQuote != std::string::npos && secondQuote != std::string::npos && firstQuote != secondQuote) {
            std::string targetUuid = input.substr(firstQuote + 1, secondQuote - firstQuote - 1);
            Protocol::UserReq req(targetUuid);
            sendPacket(Protocol::OpCode::USER_REQ, &req, sizeof(req));
            
        } else {
            std::cout << "Syntaxe incorrecte. Essayez : /user \"user_uuid\"" << std::endl;
        }
        return true;
    } else if (input.find("/messages ") == 0) {
        size_t firstQuote = input.find('"');
        size_t secondQuote = (firstQuote != std::string::npos) ? input.find('"', firstQuote + 1) : std::string::npos;

        if (firstQuote != std::string::npos && secondQuote != std::string::npos && firstQuote != secondQuote) {
            std::string targetUuid = input.substr(firstQuote + 1, secondQuote - firstQuote - 1);
            Protocol::MessagesReq req(targetUuid);
            sendPacket(Protocol::OpCode::MESSAGES_REQ, &req, sizeof(req));
            
        } else {
            std::cout << "Syntaxe incorrecte. Essayez : /messages \"user_uuid\"" << std::endl;
        }
        return true;
    } else if (input.find("/subscribe ") == 0) {
        size_t firstQuote = input.find('"');
        size_t secondQuote = (firstQuote != std::string::npos) ? input.find('"', firstQuote + 1) : std::string::npos;

        if (firstQuote != std::string::npos && secondQuote != std::string::npos && firstQuote != secondQuote) {
            std::string teamUuid = input.substr(firstQuote + 1, secondQuote - firstQuote - 1);
            
            Protocol::SubscribeReq req(teamUuid);
            sendPacket(Protocol::OpCode::SUBSCRIBE_REQ, &req, sizeof(req));
            
        } else {
            std::cout << "Syntaxe incorrecte. Essayez : /subscribe \"team_uuid\"" << std::endl;
        }
        return true;
    } else if (input.find("/subscribed") == 0) {
        size_t firstQuote = input.find('"');
        size_t secondQuote = (firstQuote != std::string::npos) ? input.find('"', firstQuote + 1) : std::string::npos;
        if (firstQuote != std::string::npos && secondQuote != std::string::npos && firstQuote != secondQuote) {
            std::string teamUuid = input.substr(firstQuote + 1, secondQuote - firstQuote - 1);
            
            Protocol::SubscribedReq req(teamUuid);
            sendPacket(Protocol::OpCode::SUBSCRIBED_REQ, &req, sizeof(req));
        } else {
            Protocol::SubscribedReq req("");
            sendPacket(Protocol::OpCode::SUBSCRIBED_REQ, &req, sizeof(req));
        }
        return true;
    } else if (input.find("/unsubscribe ") == 0) {
        size_t firstQuote = input.find('"');
        size_t secondQuote = (firstQuote != std::string::npos) ? input.find('"', firstQuote + 1) : std::string::npos;

        if (firstQuote != std::string::npos && secondQuote != std::string::npos && firstQuote != secondQuote) {
            std::string teamUuid = input.substr(firstQuote + 1, secondQuote - firstQuote - 1);
            
            Protocol::UnsubscribeReq req(teamUuid);
            sendPacket(Protocol::OpCode::UNSUBSCRIBE_REQ, &req, sizeof(req));
            
        } else {
            std::cout << "Syntaxe incorrecte. Essayez : /unsubscribe \"team_uuid\"" << std::endl;
        }
        return true;
    } else if (input.find("/use") == 0) {
        _useTeamUuid = "";
        _useChannelUuid = "";
        _useThreadUuid = "";

        size_t q1 = input.find('"');
        size_t q2 = (q1 != std::string::npos) ? input.find('"', q1 + 1) : std::string::npos;
        size_t q3 = (q2 != std::string::npos) ? input.find('"', q2 + 1) : std::string::npos;
        size_t q4 = (q3 != std::string::npos) ? input.find('"', q3 + 1) : std::string::npos;
        size_t q5 = (q4 != std::string::npos) ? input.find('"', q4 + 1) : std::string::npos;
        size_t q6 = (q5 != std::string::npos) ? input.find('"', q5 + 1) : std::string::npos;

        if (q1 != std::string::npos && q2 != std::string::npos)
            _useTeamUuid = input.substr(q1 + 1, q2 - q1 - 1);
        if (q3 != std::string::npos && q4 != std::string::npos)
            _useChannelUuid = input.substr(q3 + 1, q4 - q3 - 1);
        if (q5 != std::string::npos && q6 != std::string::npos)
            _useThreadUuid = input.substr(q5 + 1, q6 - q5 - 1);

        return true;
    } else if (input.find("/create ") == 0) {
        size_t q1 = input.find('"');
        size_t q2 = (q1 != std::string::npos) ? input.find('"', q1 + 1) : std::string::npos;
        size_t q3 = (q2 != std::string::npos) ? input.find('"', q2 + 1) : std::string::npos;
        size_t q4 = (q3 != std::string::npos) ? input.find('"', q3 + 1) : std::string::npos;

        std::string arg1 = (q1 != std::string::npos && q2 != std::string::npos) ? input.substr(q1 + 1, q2 - q1 - 1) : "";
        std::string arg2 = (q3 != std::string::npos && q4 != std::string::npos) ? input.substr(q3 + 1, q4 - q3 - 1) : "";

        if (arg1.empty()) return true;

        if (_useTeamUuid.empty()) {
            Protocol::CreateTeamReq req;
            std::strncpy(req.teamName, arg1.c_str(), Protocol::MAX_NAME_LENGTH - 1);
            std::strncpy(req.teamDesc, arg2.c_str(), Protocol::MAX_DESCRIPTION_LENGTH - 1);
            sendPacket(Protocol::OpCode::CREATE_TEAM_REQ, &req, sizeof(req));
        } else if (_useChannelUuid.empty()) {
            Protocol::CreateChannelReq req;
            std::strncpy(req.teamUuid, _useTeamUuid.c_str(), Protocol::UUID_LENGTH - 1);
            std::strncpy(req.channelName, arg1.c_str(), Protocol::MAX_NAME_LENGTH - 1);
            std::strncpy(req.channelDesc, arg2.c_str(), Protocol::MAX_DESCRIPTION_LENGTH - 1);
            sendPacket(Protocol::OpCode::CREATE_CHANNEL_REQ, &req, sizeof(req));
        } else if (_useThreadUuid.empty()) {
            Protocol::CreateThreadReq req;
            std::strncpy(req.teamUuid, _useTeamUuid.c_str(), Protocol::UUID_LENGTH - 1);
            std::strncpy(req.channelUuid, _useChannelUuid.c_str(), Protocol::UUID_LENGTH - 1);
            std::strncpy(req.threadTitle, arg1.c_str(), Protocol::MAX_NAME_LENGTH - 1);
            std::strncpy(req.threadBody, arg2.c_str(), Protocol::MAX_BODY_LENGTH - 1);
            sendPacket(Protocol::OpCode::CREATE_THREAD_REQ, &req, sizeof(req));
        } else {
            Protocol::CreateReplyReq req;
            std::strncpy(req.teamUuid, _useTeamUuid.c_str(), Protocol::UUID_LENGTH - 1);
            std::strncpy(req.threadUuid, _useThreadUuid.c_str(), Protocol::UUID_LENGTH - 1);
            std::strncpy(req.replyBody, arg1.c_str(), Protocol::MAX_BODY_LENGTH - 1);
            sendPacket(Protocol::OpCode::CREATE_REPLY_REQ, &req, sizeof(req));
        }
        return true;
    } else if (input == "/list") {
        Protocol::ListReq req;
        if (!_useTeamUuid.empty()) std::strncpy(req.teamUuid, _useTeamUuid.c_str(), Protocol::UUID_LENGTH - 1);
        if (!_useChannelUuid.empty()) std::strncpy(req.channelUuid, _useChannelUuid.c_str(), Protocol::UUID_LENGTH - 1);
        if (!_useThreadUuid.empty()) std::strncpy(req.threadUuid, _useThreadUuid.c_str(), Protocol::UUID_LENGTH - 1);
        sendPacket(Protocol::OpCode::LIST_REQ, &req, sizeof(req));
        return true;
    } else if (input == "/info") {
        Protocol::InfoReq req;
        if (!_useTeamUuid.empty()) std::strncpy(req.teamUuid, _useTeamUuid.c_str(), Protocol::UUID_LENGTH - 1);
        if (!_useChannelUuid.empty()) std::strncpy(req.channelUuid, _useChannelUuid.c_str(), Protocol::UUID_LENGTH - 1);
        if (!_useThreadUuid.empty()) std::strncpy(req.threadUuid, _useThreadUuid.c_str(), Protocol::UUID_LENGTH - 1);
        sendPacket(Protocol::OpCode::INFO_REQ, &req, sizeof(req));
        return true;
    } else {
        std::cout << "Commande non reconnue." << std::endl;
        return true;
    }
}