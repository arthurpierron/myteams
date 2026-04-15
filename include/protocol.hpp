/*
** EPITECH PROJECT, 2026
** My Teams Protocol
*/

#pragma once

#include <cstdint>
#include <cstring>
#include <string>

namespace Protocol {

    constexpr int MAX_NAME_LENGTH = 32;
    constexpr int MAX_DESCRIPTION_LENGTH = 255;
    constexpr int MAX_BODY_LENGTH = 512;
    constexpr int UUID_LENGTH = 37;
    enum class OpCode : uint8_t {
        LOGIN_REQ = 0x01,
        LOGIN_RES = 0x02,
        LOGOUT_REQ = 0x03,
        SEND_MSG_REQ = 0x04,
        NEW_MSG_EVT = 0x05,
        CREATE_THREAD_REQ = 0x06,
        THREAD_CREATED_EVT = 0x07,
        SUBSCRIBE_REQ = 0x08,
        SUBSCRIBE_RES = 0x09,
        CREATE_TEAM_REQ = 0x0C,
        TEAM_CREATED_EVT = 0x0D,
        CREATE_CHANNEL_REQ = 0x0E,
        CHANNEL_CREATED_EVT = 0x0F,
        UNSUBSCRIBE_REQ = 0x10,
        UNSUBSCRIBE_RES = 0x11,
        CREATE_REPLY_REQ = 0x12,
        REPLY_CREATED_EVT = 0x13,
        USERS_REQ = 0x0A,
        USERS_RES = 0x0B,
        USER_REQ = 0x14,
        USER_RES = 0x15,
        SUBSCRIBED_REQ = 0x16,
        SUBSCRIBED_TEAMS_RES = 0x17,
        MESSAGES_REQ = 0x18,
        MESSAGES_RES = 0x19,
        LIST_REQ = 0x1A,
        LIST_TEAMS_RES = 0x1B,
        LIST_CHANNELS_RES = 0x1C,
        LIST_THREADS_RES = 0x1D,
        LIST_REPLIES_RES = 0x1E,
        INFO_REQ = 0x1F,
        INFO_USER_RES = 0x20,
        INFO_TEAM_RES = 0x21,
        INFO_CHANNEL_RES = 0x22,
        INFO_THREAD_RES = 0x23,
        USER_LOGGED_IN_EVT = 0x24,
        USER_LOGGED_OUT_EVT = 0x25,
        ERROR_RES = 0xFF,
    };
    #pragma pack(push, 1)

    struct PacketHeader {
        OpCode command;
        uint16_t bodyLength;

        PacketHeader(OpCode cmd = OpCode::ERROR_RES, uint16_t len = 0) 
            : command(cmd), bodyLength(len) {}
    };

    struct LoginReq {
        char userName[MAX_NAME_LENGTH];

        LoginReq(const std::string& name = "") {
            std::memset(userName, 0, MAX_NAME_LENGTH);
            std::strncpy(userName, name.c_str(), MAX_NAME_LENGTH - 1);
        }
    };

    struct LoginRes {
        uint8_t status;
        char userUuid[UUID_LENGTH];

        LoginRes(uint8_t stat = 1, const std::string& uuid = "") : status(stat) {
            std::memset(userUuid, 0, UUID_LENGTH);
            std::strncpy(userUuid, uuid.c_str(), UUID_LENGTH - 1);
        }
    };

    struct SendMsgReq {
        char targetUuid[UUID_LENGTH];
        char messageBody[MAX_BODY_LENGTH];

        SendMsgReq(const std::string& target = "", const std::string& body = "") {
            std::memset(targetUuid, 0, UUID_LENGTH);
            std::strncpy(targetUuid, target.c_str(), UUID_LENGTH - 1);
            
            std::memset(messageBody, 0, MAX_BODY_LENGTH);
            std::strncpy(messageBody, body.c_str(), MAX_BODY_LENGTH - 1);
        }
    };

    struct NewMsgEvt {
        char senderUuid[UUID_LENGTH];
        char messageBody[MAX_BODY_LENGTH];

        NewMsgEvt(const std::string& sender = "", const std::string& body = "") {
            std::memset(senderUuid, 0, UUID_LENGTH);
            std::strncpy(senderUuid, sender.c_str(), UUID_LENGTH - 1);
            
            std::memset(messageBody, 0, MAX_BODY_LENGTH);
            std::strncpy(messageBody, body.c_str(), MAX_BODY_LENGTH - 1);
        }
    };

    struct CreateThreadReq {
        char teamUuid[UUID_LENGTH] = {0};
        char channelUuid[UUID_LENGTH] = {0};
        char threadTitle[MAX_NAME_LENGTH] = {0};
        char threadBody[MAX_BODY_LENGTH] = {0};
    };

    struct ThreadCreatedEvt {
        char threadUuid[UUID_LENGTH] = {0};
        char userUuid[UUID_LENGTH] = {0};
        time_t timestamp = 0;
        char threadTitle[MAX_NAME_LENGTH] = {0};
        char threadBody[MAX_BODY_LENGTH] = {0};
    };

    struct SubscribedReq {
        char teamUuid[UUID_LENGTH];

        SubscribedReq(const std::string& team = "") {
            std::memset(teamUuid, 0, UUID_LENGTH);
            std::strncpy(teamUuid, team.c_str(), UUID_LENGTH - 1);
        }
    };

    struct SubscribeRes {
        char userUuid[UUID_LENGTH];
        char teamUuid[UUID_LENGTH];

        SubscribeRes(const std::string& uUuid = "", const std::string& tUuid = "") {
            std::memset(userUuid, 0, UUID_LENGTH);
            std::strncpy(userUuid, uUuid.c_str(), UUID_LENGTH - 1);
            
            std::memset(teamUuid, 0, UUID_LENGTH);
            std::strncpy(teamUuid, tUuid.c_str(), UUID_LENGTH - 1);
        }
    };

    struct UnsubscribeReq {
        char teamUuid[UUID_LENGTH];

        UnsubscribeReq(const std::string& team = "") {
            std::memset(teamUuid, 0, UUID_LENGTH);
            std::strncpy(teamUuid, team.c_str(), UUID_LENGTH - 1);
        }
    };

    struct UnsubscribeRes { 
        char userUuid[UUID_LENGTH]; 
        char teamUuid[UUID_LENGTH]; 

        UnsubscribeRes(const std::string& user = "", const std::string& team = "") {
            std::memset(userUuid, 0, UUID_LENGTH);
            std::strncpy(userUuid, user.c_str(), UUID_LENGTH - 1);
            std::memset(teamUuid, 0, UUID_LENGTH);
            std::strncpy(teamUuid, team.c_str(), UUID_LENGTH - 1);
        }
    };

    struct CreateTeamReq {
        char teamName[MAX_NAME_LENGTH] = {0};
        char teamDesc[MAX_DESCRIPTION_LENGTH] = {0};
    };
    struct TeamCreatedEvt {
        char teamUuid[UUID_LENGTH] = {0};
        char teamName[MAX_NAME_LENGTH] = {0};
        char teamDesc[MAX_DESCRIPTION_LENGTH] = {0};
    };

    struct CreateChannelReq {
        char teamUuid[UUID_LENGTH] = {0};
        char channelName[MAX_NAME_LENGTH] = {0};
        char channelDesc[MAX_DESCRIPTION_LENGTH] = {0};
    };
    struct ChannelCreatedEvt {
        char channelUuid[UUID_LENGTH] = {0};
        char channelName[MAX_NAME_LENGTH] = {0};
        char channelDesc[MAX_DESCRIPTION_LENGTH] = {0};
    };

    struct CreateReplyReq {
        char teamUuid[UUID_LENGTH] = {0};
        char threadUuid[UUID_LENGTH] = {0};
        char replyBody[MAX_BODY_LENGTH] = {0};
    };

    struct ReplyCreatedEvt {
        char teamUuid[UUID_LENGTH] = {0};
        char threadUuid[UUID_LENGTH] = {0};
        char userUuid[UUID_LENGTH] = {0};
        time_t timestamp = 0;
        char replyBody[MAX_BODY_LENGTH] = {0};
    };

    struct UsersReq {};

    struct UsersRes {
        char userUuid[UUID_LENGTH];
        char userName[MAX_NAME_LENGTH];
        uint8_t isLoggedIn;

        UsersRes(const std::string& uuid = "", const std::string& name = "", uint8_t status = 0) {
            std::memset(userUuid, 0, UUID_LENGTH);
            std::strncpy(userUuid, uuid.c_str(), UUID_LENGTH - 1);
            
            std::memset(userName, 0, MAX_NAME_LENGTH);
            std::strncpy(userName, name.c_str(), MAX_NAME_LENGTH - 1);
            
            isLoggedIn = status;
        }
    };

    struct UserReq {
        char userUuid[UUID_LENGTH];

        UserReq(const std::string& uuid = "") {
            std::memset(userUuid, 0, UUID_LENGTH);
            std::strncpy(userUuid, uuid.c_str(), UUID_LENGTH - 1);
        }
    };

    struct UserRes {
        char userUuid[UUID_LENGTH];
        char userName[MAX_NAME_LENGTH];
        uint8_t isLoggedIn;

        UserRes(const std::string& uuid = "", const std::string& name = "", uint8_t status = 0) {
            std::memset(userUuid, 0, UUID_LENGTH);
            std::strncpy(userUuid, uuid.c_str(), UUID_LENGTH - 1);
            
            std::memset(userName, 0, MAX_NAME_LENGTH);
            std::strncpy(userName, name.c_str(), MAX_NAME_LENGTH - 1);
            
            isLoggedIn = status;
        }
    };

    struct SubscribeReq {
        char teamUuid[UUID_LENGTH];

        SubscribeReq(const std::string& team = "") {
            std::memset(teamUuid, 0, UUID_LENGTH);
            std::strncpy(teamUuid, team.c_str(), UUID_LENGTH - 1);
        }
    };

    struct SubscribedTeamsRes {
        char teamUuid[UUID_LENGTH];
        char teamName[MAX_NAME_LENGTH];
        char teamDescription[MAX_DESCRIPTION_LENGTH];

        SubscribedTeamsRes(const std::string& uuid = "", const std::string& name = "", const std::string& desc = "") {
            std::memset(teamUuid, 0, UUID_LENGTH);
            std::strncpy(teamUuid, uuid.c_str(), UUID_LENGTH - 1);
            
            std::memset(teamName, 0, MAX_NAME_LENGTH);
            std::strncpy(teamName, name.c_str(), MAX_NAME_LENGTH - 1);

            std::memset(teamDescription, 0, MAX_DESCRIPTION_LENGTH);
            std::strncpy(teamDescription, desc.c_str(), MAX_DESCRIPTION_LENGTH - 1);
        }
    };

    struct MessagesReq {
        char targetUuid[UUID_LENGTH];

        MessagesReq(const std::string& target = "") {
            std::memset(targetUuid, 0, UUID_LENGTH);
            std::strncpy(targetUuid, target.c_str(), UUID_LENGTH - 1);
        }
    };

    struct MessagesRes {
        char senderUuid[UUID_LENGTH];
        time_t timestamp;
        char messageBody[MAX_BODY_LENGTH];

        MessagesRes(const std::string& sender = "", time_t time = 0, const std::string& body = "") {
            std::memset(senderUuid, 0, UUID_LENGTH);
            std::strncpy(senderUuid, sender.c_str(), UUID_LENGTH - 1);
            
            timestamp = time;
            
            std::memset(messageBody, 0, MAX_BODY_LENGTH);
            std::strncpy(messageBody, body.c_str(), MAX_BODY_LENGTH - 1);
        }
    };

    struct ListReq {
        char teamUuid[UUID_LENGTH] = {0};
        char channelUuid[UUID_LENGTH] = {0};
        char threadUuid[UUID_LENGTH] = {0};
    };

    struct ListTeamsRes {
        char teamUuid[UUID_LENGTH] = {0};
        char teamName[MAX_NAME_LENGTH] = {0};
        char teamDesc[MAX_DESCRIPTION_LENGTH] = {0};
    };

    struct ListChannelsRes {
        char channelUuid[UUID_LENGTH] = {0};
        char channelName[MAX_NAME_LENGTH] = {0};
        char channelDesc[MAX_DESCRIPTION_LENGTH] = {0};
    };

    struct ListThreadsRes {
        char threadUuid[UUID_LENGTH] = {0};
        char authorUuid[UUID_LENGTH] = {0};
        time_t timestamp = 0;
        char threadTitle[MAX_NAME_LENGTH] = {0};
        char threadBody[MAX_BODY_LENGTH] = {0};
    };

    struct ListRepliesRes {
        char threadUuid[UUID_LENGTH] = {0};
        char authorUuid[UUID_LENGTH] = {0};
        time_t timestamp = 0;
        char replyBody[MAX_BODY_LENGTH] = {0};
    };

    struct InfoReq {
        char teamUuid[UUID_LENGTH] = {0};
        char channelUuid[UUID_LENGTH] = {0};
        char threadUuid[UUID_LENGTH] = {0};
    };

    struct InfoUserRes {
        char userUuid[UUID_LENGTH] = {0};
        char userName[MAX_NAME_LENGTH] = {0};
        uint8_t isLoggedIn = 0;
    };

    struct InfoTeamRes {
        char teamUuid[UUID_LENGTH] = {0};
        char teamName[MAX_NAME_LENGTH] = {0};
        char teamDesc[MAX_DESCRIPTION_LENGTH] = {0};
    };

    struct InfoChannelRes {
        char channelUuid[UUID_LENGTH] = {0};
        char channelName[MAX_NAME_LENGTH] = {0};
        char channelDesc[MAX_DESCRIPTION_LENGTH] = {0};
    };

    struct InfoThreadRes {
        char threadUuid[UUID_LENGTH] = {0};
        char authorUuid[UUID_LENGTH] = {0};
        time_t timestamp = 0;
        char threadTitle[MAX_NAME_LENGTH] = {0};
        char threadBody[MAX_BODY_LENGTH] = {0};
    };

    struct UserEvent {
        char userUuid[UUID_LENGTH];
        char userName[MAX_NAME_LENGTH];

        UserEvent(const std::string& uuid = "", const std::string& name = "") {
            std::memset(userUuid, 0, UUID_LENGTH);
            std::strncpy(userUuid, uuid.c_str(), UUID_LENGTH - 1);
            
            std::memset(userName, 0, MAX_NAME_LENGTH);
            std::strncpy(userName, name.c_str(), MAX_NAME_LENGTH - 1);
        }

    };

    enum class ErrorType : uint8_t {
        UNKNOWN_TEAM,
        UNKNOWN_CHANNEL,
        UNKNOWN_THREAD,
        UNKNOWN_USER,
        UNAUTHORIZED,
        ALREADY_EXIST
    };

    struct ErrorRes {
        ErrorType errorType;
        char unknownUuid[UUID_LENGTH];

        ErrorRes(ErrorType type = ErrorType::UNAUTHORIZED, const std::string& uuid = "") {
            errorType = type;
            std::memset(unknownUuid, 0, UUID_LENGTH);
            std::strncpy(unknownUuid, uuid.c_str(), UUID_LENGTH - 1);
        }
    };

    #pragma pack(pop)
}