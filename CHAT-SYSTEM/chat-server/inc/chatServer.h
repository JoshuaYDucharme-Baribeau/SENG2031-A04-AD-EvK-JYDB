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

//#include <pthread.h>
#include <stdbool.h>
#include "../../Common/inc/common.h"


typedef struct ClientInfo{
    int socketFD;
    char userID[MAX_USER_NAME];
    char ipAddress[IP_ADDRESS_LENGTH];
    pthread_t threadID;
    bool isActive;
} ClientInfo;

typedef struct Message Message;
typedef struct ServerState ServerState;

typedef struct MessageQueue{
    Message* head;
    Message* tail;
    pthread_mutex_t queueLock;
    pthread_cond_t hasMessages;
} MessageQueue;

typedef struct ClientThreadArgs {
    ServerState* server;
    bool slotIndex;
} ClientThreadArgs;

struct ServerState {
    int serverSocketFD;
    int activeClientCount;
    bool isRunning;
    bool hadFirstClient;
    ClientInfo clients[MAX_CLIENTS];
    pthread_mutex_t clientsLock;
    MessageQueue broadcastQueue;
};

struct Message {
    Envelope envelope;
    struct Message* next;
};

// Server actual prototypes
int startupServer(ServerState* server, int port);
void runningServer(ServerState* server);
void killServer(ServerState* server);

// Client management prototypes
int addNewClient(ServerState* server, int clientFD, const char* ipAddress);
void killClient(ServerState* server, int slotIndex);
void broadcastMessages(ServerState* server);
// void clientThread();
// void broadcastThread();

// Queue prototypes
void makeQueue(MessageQueue* queue);
void queueMessage(MessageQueue* queue, const Envelope* envelope);
void deleteMessage(MessageQueue* queue, Envelope* envelope, const ServerState* server);
void killQueue(MessageQueue* queue);

// Envelope prototypes
int sendEnvelope(int socketFD, const Envelope* envelope);
int recvEnvelope(int socketFD, Envelope* envelope);

#endif