# MyTeams - Protocol Specification

Custom binary protocol for the MyTeams client/server architecture.

## Packet Layout
Every message sent over the network follows this exact binary structure:
`[ OpCode (uint8_t) ] [ BodyLength (uint16_t) ] [ Payload (binary struct) ]`

**Hardcoded limits:**
- UUID: 37 bytes
- Name/Title: 32 bytes
- Description: 255 bytes
- Body: 512 bytes

---

## 1. Client Requests (Client -> Server)

**Auth & Users**
- `0x01 LOGIN_REQ` : `<LoginReq>`
- `0x03 LOGOUT_REQ` : `(empty)`
- `0x0A USERS_REQ` : `(empty)`
- `0x14 USER_REQ` : `<UserReq>`

**Messages**
- `0x04 SEND_MSG_REQ` : `<SendMsgReq>`
- `0x18 MESSAGES_REQ` : `<MessagesReq>`

**Subscriptions**
- `0x08 SUBSCRIBE_REQ` : `<SubscribeReq>`
- `0x10 UNSUBSCRIBE_REQ` : `<UnsubscribeReq>`
- `0x16 SUBSCRIBED_REQ` : `<SubscribedReq>`

**Creation (CRUD)**
- `0x0C CREATE_TEAM_REQ` : `<CreateTeamReq>`
- `0x0E CREATE_CHANNEL_REQ` : `<CreateChannelReq>`
- `0x06 CREATE_THREAD_REQ` : `<CreateThreadReq>`
- `0x12 CREATE_REPLY_REQ` : `<CreateReplyReq>`

**Info & Display**
- `0x1A LIST_REQ` : `<ListReq>`
- `0x1F INFO_REQ` : `<InfoReq>`

---

## 2. Server Responses & Events (Server -> Client)

### Responses (Direct answers to requests)
- `0x02 LOGIN_RES` : `<LoginRes>`
- `0x09 SUBSCRIBE_RES` : `<SubscribeRes>`
- `0x0B USERS_RES` : `<UsersRes>`
- `0x11 UNSUBSCRIBE_RES` : `<UnsubscribeRes>`
- `0x15 USER_RES` : `<UserRes>`
- `0x17 SUBSCRIBED_TEAMS_RES`: `<SubscribedTeamsRes>`
- `0x19 MESSAGES_RES` : `<MessagesRes>`
- `0x1B LIST_TEAMS_RES` : `<ListTeamsRes>`
- `0x1C LIST_CHANNELS_RES` : `<ListChannelsRes>`
- `0x1D LIST_THREADS_RES` : `<ListThreadsRes>`
- `0x1E LIST_REPLIES_RES` : `<ListRepliesRes>`
- `0x20 INFO_USER_RES` : `<InfoUserRes>`
- `0x21 INFO_TEAM_RES` : `<InfoTeamRes>`
- `0x22 INFO_CHANNEL_RES` : `<InfoChannelRes>`
- `0x23 INFO_THREAD_RES` : `<InfoThreadRes>`

### Events (Asynchronous broadcasts)
- `0x05 NEW_MSG_EVT` : `<NewMsgEvt>` (Received a private message)
- `0x07 THREAD_CREATED_EVT` : `<ThreadCreatedEvt>`
- `0x0D TEAM_CREATED_EVT` : `<TeamCreatedEvt>`
- `0x0F CHANNEL_CREATED_EVT` : `<ChannelCreatedEvt>`
- `0x13 REPLY_CREATED_EVT` : `<ReplyCreatedEvt>`
- `0x24 USER_LOGGED_IN_EVT` : `<UserEvent>` (A user connected)
- `0x25 USER_LOGGED_OUT_EVT` : `<UserEvent>` (A user disconnected)

### Errors
- `0xFF ERROR_RES` : `<ErrorRes>`

The `ErrorRes` payload contains the target UUID and an `ErrorType` code:
- `0x00`: `UNKNOWN_TEAM`
- `0x01`: `UNKNOWN_CHANNEL`
- `0x02`: `UNKNOWN_THREAD`
- `0x03`: `UNKNOWN_USER`
- `0x04`: `UNAUTHORIZED`
- `0x05`: `ALREADY_EXIST`