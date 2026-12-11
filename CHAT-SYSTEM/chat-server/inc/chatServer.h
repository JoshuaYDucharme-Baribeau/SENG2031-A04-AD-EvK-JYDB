/*
* File         : chatServer.h
* Project      : Can-We-Talk?
* Programmers  :
*   Alyx Deland, Josh Ducharme-Baribeau, Erik Vankooy
* First Version: 03/12/2026
* Description  :
*   Contains prototypes and structs for chat server.
*/
#ifndef CHAT_SERVER_H
#define CHAT_SERVER_H

#include "../../Common/inc/common.h"


typedef struct {
    int socketFD;
    char userID[MAX_USER_NAME];
    char ipAddress[IP_ADDRESS_LENGTH];
    //pthread_t threadID;
    bool isActive;
} ClientInfo;

typedef struct Message {
    PrettyMessage packet;
    struct Message *next;
} Message;

typedef struct {
    Message *head;
    Message *tail;
} MessageQueue;

typedef struct {
    int serverSocketFD;
    int activeClientCount;
    bool isRunning;
    bool hadFirstClient;
    ClientInfo clients[MAX_CLIENTS];
    //pthread_mutex_t clientsLock;
    MessageQueue broadCastQueue;
} ServerState;


#endif