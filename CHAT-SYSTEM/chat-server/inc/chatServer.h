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

#include <pthread.h>
#include <stdbool.h>
#include "../../Common/inc/common.h"

#define EXIT_COMMAND ">>bye<<"

typedef struct ClientInfo ClientInfo;
typedef struct Message Message;
typedef struct MessageQueue MessageQueue;
typedef struct ClientThreadArgs ClientThreadArgs;
typedef struct ServerState ServerState;

struct ClientInfo {
    int socketFD;
    char userID[MAX_USER_NAME];
    char ipAddress[IP_ADDRESS_LENGTH];
    pthread_t threadID;
    bool isActive;
};

struct Message {
    Envelope envelope;
    Message* next;
};

struct MessageQueue {
    Message* head;
    Message* tail;
    pthread_mutex_t queueLock;
    pthread_cond_t hasMessages;
};

struct ServerState {
    int serverSocketFD;
    int activeClientCount;
    bool isRunning;
    bool hadFirstClient;
    ClientInfo clients[MAX_CLIENTS];
    pthread_mutex_t clientsLock;
    MessageQueue broadcastQueue;
};

struct ClientThreadArgs {
    ServerState* server;
    int slotIndex;
};

// Server actual prototypes
int startupServer(ServerState* server, int port);
void runningServer(ServerState* server);
void killServer(ServerState* server);

// Client management prototypes
int addNewClient(ServerState* server, int clientFD, const char* ipAddress);
void killClient(ServerState* server, int slotIndex);
void handleNewClient(ServerState* server);
void handleClientInput(ServerState* server, int slotIndex);
void broadcastMessages(ServerState* server);

// Thread prototypes
void* clientThread(void* arg);
void* broadcastThread(void* arg);

// Queue prototypes
void makeQueue(MessageQueue* queue);
void queueMessage(MessageQueue* queue, const Envelope* envelope);
int deleteMessage(MessageQueue* queue, Envelope* envelope, const ServerState* server);
void killQueue(MessageQueue* queue);

// Envelope prototypes
int sendEnvelope(int socketFD, const Envelope* envelope);
int recvEnvelope(int socketFD, Envelope* envelope);

#endif