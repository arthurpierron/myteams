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
        ERROR_RES = 0xFF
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

    #pragma pack(pop)
}