EPITECH MyTeams Protocol (Binary Specification)

General Rules & Packet Structure
Every communication between the Client and the Server MUST be encapsulated in a binary packet.
Each packet starts with a mandatory PacketHeader of 3 bytes, immediately followed by the binary payload (if any).

[ OpCode (uint8_t: 1 byte) ] [ bodyLength (uint16_t: 2 bytes) ] [ Payload (binary structure) ]

All UUIDs are 37 bytes. Names are 32 bytes. Descriptions are 255 bytes. Message bodies are 512 bytes.
The following are the mandatory MyTeams commands from Client to Server (Requests):

Note: <Payload> represents the specific binary structure sent after the header.

Connection & Users
LOGIN_REQ       <LoginReq>      : Authenticate or register a user to the server.
LOGOUT_REQ      (No payload)    : Disconnect the client from the server.
USERS_REQ       (No payload)    : Request the list of all users on the domain.
USER_REQ        <UserReq>       : Get details about a specific requested user.

Private Messaging
SEND_MSG_REQ    <SendMsgReq>    : Send a private message to a specific user.
MESSAGES_REQ    <MessagesReq>   : Request the full message history exchanged with a specific user.

Subscriptions
SUBSCRIBE_REQ   <SubscribeReq>  : Subscribe to the events of a specific team.
UNSUBSCRIBE_REQ <UnsubscribeReq>: Unsubscribe from a specific team.
SUBSCRIBED_REQ  <SubscribedReq> : List all subscribed teams (if payload is empty) OR list all users subscribed to a specific team.

Creation (Contextual)
CREATE_TEAM_REQ <CreateTeamReq> : Create a new team.
CREATE_CHANNEL_REQ <CreateChanReq>: Create a new channel within a team.
CREATE_THREAD_REQ <CreateThrReq>: Create a new thread within a channel.
CREATE_REPLY_REQ <CreateRepReq> : Create a new reply within a thread.

Display (Contextual)
LIST_REQ        <ListReq>       : List sub-resources based on the provided context (Teams, Channels, Threads, or Replies).
INFO_REQ        <InfoReq>       : Get details of the current resource based on context.
Command-Reply Sequences (Mandatory part)

The server reply is defined to contain a specific OpCode (Event or Response), followed by the payload size, and the binary payload itself.
If an error occurs, the server responds with the ERROR_RES (0xFF) OpCode containing the specific error type.

-> : Request command from client to server
<- : Reply from server to client

Login & Disconnect
LOGIN_REQ ->
<- 0x02 (LOGIN_RES)
<- 0xFF (ERROR_RES)

LOGOUT_REQ ->
(No response, server closes connection)

User Data Retrieval
USERS_REQ ->
<- 0x0B (USERS_RES) [Sent multiple times, once per user]
USER_REQ ->
<- 0x15 (USER_RES)
<- 0xFF (ERROR_RES: UNKNOWN_USER)

Private Messages
SEND_MSG_REQ ->
<- 0x05 (NEW_MSG_EVT) [Broadcasted to the target user]
<- 0xFF (ERROR_RES: UNKNOWN_USER)
MESSAGES_REQ ->
<- 0x19 (MESSAGES_RES) [Sent multiple times, once per message]
<- 0xFF (ERROR_RES: UNKNOWN_USER)

Subscriptions
SUBSCRIBE_REQ ->
<- 0x09 (SUBSCRIBE_RES)
<- 0xFF (ERROR_RES: UNKNOWN_TEAM)
SUBSCRIBED_REQ ->
<- 0x17 (SUBSCRIBED_TEAMS_RES) [If team UUID is empty]
<- 0x0B (USERS_RES) [If team UUID is provided]

Resource Creation (CRUD - Examples)
CREATE_TEAM_REQ ->
<- 0x0D (TEAM_CREATED_EVT)
<- 0xFF (ERROR_RES: ALREADY_EXIST / UNAUTHORIZED)
CREATE_CHANNEL_REQ ->
<- 0x0F (CHANNEL_CREATED_EVT)
<- 0xFF (ERROR_RES: UNKNOWN_TEAM / UNAUTHORIZED)

Listing & Info
LIST_REQ ->
<- 0x1B (LIST_TEAMS_RES) / 0x1C (CHANNELS) / 0x1D (THREADS) / 0x1E (REPLIES)
<- 0xFF (ERROR_RES: UNKNOWN_XXX)
Hexadecimal Order List of Server Reply Codes (OpCodes)

[0x00 - 0x1F] Standard Responses & Events
0x02 LOGIN_RES            : Sent in response to a successful login.
0x05 NEW_MSG_EVT          : Asynchronous event sent when a private message is received.
0x07 THREAD_CREATED_EVT   : Broadcasted when a thread is created.
0x09 SUBSCRIBE_RES        : Confirm successful subscription.
0x0B USERS_RES            : Contains data of a user (used for listing users).
0x0D TEAM_CREATED_EVT     : Broadcasted when a team is created.
0x0F CHANNEL_CREATED_EVT  : Broadcasted when a channel is created.
0x11 UNSUBSCRIBE_RES      : Confirm successful unsubscription.
0x13 REPLY_CREATED_EVT    : Broadcasted when a reply is added to a thread.
0x15 USER_RES             : Contains data of one specific requested user.
0x17 SUBSCRIBED_TEAMS_RES : Contains data of a team the user is subscribed to.
0x19 MESSAGES_RES         : Contains one private message history record.

[0x1A - 0x23] Contextual Read (List & Info)
0x1B LIST_TEAMS_RES       : One team record for /list.
0x1C LIST_CHANNELS_RES    : One channel record for /list.
0x1D LIST_THREADS_RES     : One thread record for /list.
0x1E LIST_REPLIES_RES     : One reply record for /list.
0x20 INFO_USER_RES        : Details of the currently connected user.
0x21 INFO_TEAM_RES        : Details of the current context team.
0x22 INFO_CHANNEL_RES     : Details of the current context channel.
0x23 INFO_THREAD_RES      : Details of the current context thread.

[0xFF] Errors (ERROR_RES)
0xFF ERROR_RES : Request failed. Contains an ErrorType enum indicating the reason:
- 0x00 : UNKNOWN_TEAM
- 0x01 : UNKNOWN_CHANNEL
- 0x02 : UNKNOWN_THREAD
- 0x03 : UNKNOWN_USER
- 0x04 : UNAUTHORIZED (User not logged in)
- 0x05 : ALREADY_EXIST