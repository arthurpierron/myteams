/*
** EPITECH PROJECT, 2026
** My Teams Protocol
** File description:
** Shared network protocol structures and constants
*/

#ifndef PROTOCOL_H_
#define PROTOCOL_H_

#include <stdint.h>

#define MAX_NAME_LENGTH 32
#define MAX_DESCRIPTION_LENGTH 255
#define MAX_BODY_LENGTH 512

#define UUID_LENGTH 37

typedef enum {
    CMD_LOGIN_REQ = 0x01,
    CMD_LOGIN_RES = 0x02,
    CMD_LOGOUT_REQ = 0x03,
    
    CMD_SEND_MSG_REQ = 0x04,
    CMD_NEW_MSG_EVT = 0x05,
    
    CMD_ERROR_RES = 0xFF
} op_code_t;

typedef struct __attribute__((packed)) {
    uint8_t command;
    uint16_t body_length;
} packet_header_t;

typedef struct __attribute__((packed)) {
    char user_name[MAX_NAME_LENGTH];
} login_req_t;

typedef struct __attribute__((packed)) {
    uint8_t status;
    char user_uuid[UUID_LENGTH];
} login_res_t;

typedef struct __attribute__((packed)) {
    char target_uuid[UUID_LENGTH];
    char message_body[MAX_BODY_LENGTH];
} send_msg_req_t;

typedef struct __attribute__((packed)) {
    char sender_uuid[UUID_LENGTH];
    char message_body[MAX_BODY_LENGTH];
} new_msg_evt_t;

typedef struct __attribute__((packed)) {
    char error_message[MAX_DESCRIPTION_LENGTH];
} error_res_t;

#endif /* PROTOCOL_H_ */