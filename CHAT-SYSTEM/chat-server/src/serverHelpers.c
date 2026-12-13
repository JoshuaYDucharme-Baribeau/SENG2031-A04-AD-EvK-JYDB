/*
* File         : serverHelpers.c
* Project      : Can-We-Talk?
* Programmers  :
*   Alyx Deland, Josh Ducharme-Baribeau, Erik Vankooy
* First Version: 12/12/2026
* Description  :
*   Helper functions for the chat server.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "../inc/chatServer.h"


/*
* Function   : startupServer
* Desctiption:
*   Starts the Server and it's necessities.
* Parameters :
*   ServerState* server - Pointer to master server state.
*   int port            - Port to bind with.
* Returns    : 
*   int - 0 on success, -1 on failure.
*/
int startupServer(ServerState* server, int port) {
    struct sockaddr_in serverAddr;
    int optVal = 1;
    errno = 0;

    if (server == NULL) return -1;

    server->serverSocketFD = -1;
    server->activeClientCount = 0;
    server->isRunning = true;
    server->hadFirstClient = false;

    for (int i = 0; i < MAX_CLIENTS; i++) {
        server->clients[i].socketFD = -1;
        server->clients[i].isActive = false;
        server->clients[i].threadID = (pthread_t)0;

        for (int j = 0; j < MAX_USER_NAME; j++) {
            server->clients[i].userID[j] = '\0';
        }
        for (int j = 0; j < IP_ADDRESS_LENGTH; j++) {
            server->clients[i].ipAddress[j] = '\0';
        }
    }

    if (pthread_mutex_init(&server->clientsLock, NULL) != 0) {
        perror("pthread_mutex_init (clientsLock)");
        return -1;
    }

    makeQueue(&server->broadcastQueue);

    server->serverSocketFD = socket(AF_INET, SOCK_STREAM, 0);
    if (server->serverSocketFD < 0) {
        perror("socket");
        pthread_mutex_destroy(&server->clientsLock);
        killQueue(&server->broadcastQueue);
        return -1;
    }

    setsockopt(server->serverSocketFD, SOL_SOCKET, SO_REUSEADDR, &optVal, sizeof(optVal));

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    serverAddr.sin_port = htons((uint16_t)port);
    for (int i = 0; i < (int)sizeof(serverAddr.sin_zero); i++) {
        serverAddr.sin_zero[i] = 0;
    }

    if (bind(server->serverSocketFD, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        perror("bind");
        close(server->serverSocketFD);
        server->serverSocketFD = -1;
        pthread_mutex_destroy(&server->clientsLock);
        killQueue(&server->broadcastQueue);
        return -1;
    }

    if (listen(server->serverSocketFD, MAX_CLIENTS) < 0) {
        perror("listen");
        close(server->serverSocketFD);
        server->serverSocketFD = -1;
        pthread_mutex_destroy(&server->clientsLock);
        killQueue(&server->broadcastQueue);
        return -1;
    }

    return 0;
}

/*
* Function   : runningServer
* Desctiption:
*   Main running loop.
* Parameters :
*   ServerState* server - Pointer to master server state.
* Returns    : 
*   void - End if server dead or threading failed.
*/
void runningServer(ServerState* server) {
    pthread_t broadcastTID;

    if (server == NULL) return;

    if (pthread_create(&broadcastTID, NULL, broadcastThread, server) != 0) {
        perror("pthread_create (broadcastThread)");
        server->isRunning = false;
        return;
    }

    while (server->isRunning) {
        struct sockaddr_in clientAddr;
        socklen_t addrlen = sizeof(clientAddr);
        char clientIP[IP_ADDRESS_LENGTH];

        for (int i = 0; i < IP_ADDRESS_LENGTH; i++) clientIP[i] = '\0';

        int clientFD = accept(server->serverSocketFD, (struct sockaddr*)&clientAddr, &addrlen);
        if (clientFD < 0) {
            if (!server->isRunning || errno == EBADF || errno == EINVAL) break;
            if (errno == EINTR) continue;
            else continue;
        }

        if (inet_ntop(AF_INET, &clientAddr.sin_addr, clientIP, IP_ADDRESS_LENGTH) == NULL) {
            strncpy(clientIP, "0.0.0.0", IP_ADDRESS_LENGTH - 1);
            clientIP[IP_ADDRESS_LENGTH - 1] = '\0';
        }

        int slotIndex = addNewClient(server, clientFD, clientIP);
        if (slotIndex < 0) {
            close(clientFD);
            continue;
        }

        ClientThreadArgs* args = (ClientThreadArgs*)malloc(sizeof(ClientThreadArgs));
        if (args == NULL) {
            killClient(server, slotIndex);
            continue;
        }

        args->server = server;
        args->slotIndex = slotIndex;

        pthread_t clientTID;
        if (pthread_create(&clientTID, NULL, clientThread, args) != 0) {
            free(args);
            killClient(server, slotIndex);
            continue;
        }

        pthread_mutex_lock(&server->clientsLock);
        server->clients[slotIndex].threadID = clientTID;
        pthread_mutex_unlock(&server->clientsLock);

        pthread_detach(clientTID);
    }

    // Wake broadcastThread so it can exit cleanly
    pthread_mutex_lock(&server->broadcastQueue.queueLock);
    pthread_cond_broadcast(&server->broadcastQueue.hasMessages);
    pthread_mutex_unlock(&server->broadcastQueue.queueLock);

    pthread_join(broadcastTID, NULL);
}

/*
* Function   : killServer
* Desctiption:
*   Kills the Server and necessities.
* Parameters :
*   ServerState* server - Pointer to master server state.
* Returns    : 
*   void - End if server dead.
*/
void killServer(ServerState* server) {
    if (server == NULL) return;

    pthread_mutex_lock(&server->clientsLock);
    for (int i =0; i < MAX_CLIENTS; i++) {
        if (server->clients[i].isActive && server->clients[i].socketFD >= 0) {
            close(server->clients[i].socketFD);
            server->clients[i].socketFD = -1;
            server->clients[i].isActive = false;
        }
    }

    if (server->serverSocketFD >= 0) {
        close(server->serverSocketFD);
        server->serverSocketFD = -1;
    }
    pthread_mutex_unlock(&server->clientsLock);
    killQueue(&server->broadcastQueue);
    pthread_mutex_destroy(&server->clientsLock);
}

/*
* Function   : addNewClient
* Desctiption:
*   Adds a new Client to the list, if space available.
* Parameters :
*   ServerState* server   - Pointer to master server state.
*   int clientFD          - Accepted client's file descriptor.
*   const char* ipAddress - IPv4 address string.
* Returns    : 
*   int - Client slot index, or -1 if full.
*/
int addNewClient(ServerState* server, int clientFD, const char* ipAddress) {
    int assignedSlot = -1;
    if (server == NULL || ipAddress == NULL) return -1;


    pthread_mutex_lock(&server->clientsLock);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (!server->clients[i].isActive) {
            server->clients[i].socketFD = clientFD;
            server->clients[i].isActive = true;
            strncpy(server->clients[i].ipAddress, ipAddress, IP_ADDRESS_LENGTH - 1);
            server->clients[i].ipAddress[IP_ADDRESS_LENGTH - 1] = '\0';
            server->clients[i].userID[0] = '\0';

            server->activeClientCount++;
            server->hadFirstClient = true;
            assignedSlot = i;
            return i;
        }
    }
    pthread_mutex_unlock(&server->clientsLock);
    return assignedSlot;
}

/*
* Function   : killClient
* Desctiption:
*   Kills a Client by slotIndex, triggers shutdown if all dead.
* Parameters :
*   ServerState* server - Pointer to master server state.
*   int slotIndex       - Index of client to kill.
* Returns    : 
*   void - End if server dead or index OOR.
*/
void killClient(ServerState* server, int slotIndex) {
    if (server == NULL || slotIndex < 0 || slotIndex >= MAX_CLIENTS) return;

    pthread_mutex_lock(&server->clientsLock);
    if (server->clients[slotIndex].isActive) {
        if (server->clients[slotIndex].socketFD >= 0) {
            close(server->clients[slotIndex].socketFD);
            server->clients[slotIndex].socketFD = -1;
        }
        server->clients[slotIndex].isActive = false;
        server->clients[slotIndex].userID[0] = '\0';
        server->clients[slotIndex].ipAddress[0] = '\0';

        server->activeClientCount--;

        if (server->hadFirstClient && server->activeClientCount <= 0) {
            server->isRunning = false;
            if (server->serverSocketFD >= 0) {
                close(server->serverSocketFD);
                server->serverSocketFD = -1;
            }
        }
    }
    pthread_mutex_unlock(&server->clientsLock);
}

/*
* Function   : handleNewClient
* Desctiption:
*   Accepts an incoming connection and adds it to ServerState.
* Parameters :
*   ServerState* server - Pointer to master server state.
* Returns    : 
*   void - End if server dead or client has no file descriptor.
*/
void handleNewClient(ServerState* server) {
    struct sockaddr_in clientAddr;
    socklen_t addrlen = sizeof(clientAddr);
    char clientIP[IP_ADDRESS_LENGTH];

    if (server == NULL) return;

    int clientFD = accept(server->serverSocketFD, (struct sockaddr*)&clientAddr, &addrlen);
    if (clientFD < 0) return;

    if (inet_ntop(AF_INET, &clientAddr, clientIP, sizeof(clientIP)) == NULL) {
        strncpy(clientIP, "0.0.0.0", sizeof(clientIP) - 1);
        clientIP[sizeof(clientIP) - 1] = '\0';
    }

    if (addNewClient(server, clientFD, clientIP) < 0) {
        close(clientFD);
    }
}

/*
* Function   : handleClientInput
* Desctiption:
*   Reads and Envelope from a client socket, handles >>bye<<, and queues broadcasts.
* Parameters :
*   ServerState* server - Pointer to master server state.
*   int slotIndex       - Index of client with data ready.
* Returns    : 
*   void - End if server dead, index OOR, recvEnvelope fails, empty message, or
*          exit command recieved.
*/
void handleClientInput(ServerState* server, int slotIndex) {
    Envelope incoming;
    int clientFD;

    if (server == NULL || slotIndex < 0 || slotIndex >= MAX_CLIENTS) return;

    incoming.senderIP[0] = '\0';
    incoming.senderName[0] = '\0';
    incoming.rawMessage[0] = '\0';
    incoming.messageId = 0;
    incoming.chunkIndex = 0;
    incoming.chunkCount = 0;

    clientFD = server->clients[slotIndex].socketFD;
    if (!recvEnvelope(clientFD, &incoming)) {
        killClient(server, slotIndex);
        return;
    }

    incoming.senderName[MAX_USER_NAME - 1] = '\0';
    incoming.rawMessage[MAX_MSG_INPUT - 1] = '\0';

    if (incoming.senderName[0] != '\0') {
        strncpy(server->clients[slotIndex].userID, incoming.senderName, MAX_USER_NAME -1);
        server->clients[slotIndex].userID[MAX_USER_NAME - 1] = '\0';
    }

    if (strcmp(incoming.rawMessage, EXIT_COMMAND) == 0) {
        killClient(server, slotIndex);
        return;
    }

    if (incoming.rawMessage[0] == '\0' && incoming.messageId == 0) {
        return;
    }

    strncpy(incoming.senderIP, server->clients[slotIndex].ipAddress, IP_ADDRESS_LENGTH - 1);
    incoming.senderIP[IP_ADDRESS_LENGTH - 1] = '\0';

    queueMessage(&server->broadcastQueue, &incoming);
}

/*
* Function   : broadcastMessages
* Desctiption:
*   Broadcasts queued messages to active clients.
* Parameters :
*   ServerState* server - Pointer to master server state.
* Returns    : None.
*/
void broadcastMessages(ServerState* server) {
    Envelope leaving;
    leaving.senderIP[0] = '\0';
    leaving.senderName[0] = '\0';
    leaving.rawMessage[0] = '\0';
    leaving.messageId = 0;
    leaving.chunkIndex = 0;
    leaving.chunkCount = 0;
    
    while (deleteMessage(&server->broadcastQueue, &leaving, server)) {
        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (server->clients[i].isActive && server->clients[i].socketFD >= 0) {
                sendEnvelope(server->clients[i].socketFD, &leaving);
            }
        }
    }
}

/*
* Function   : clientThread
* Desctiption:
*   .
* Parameters :
*   void* arg - .
* Returns    : 
*   NULL.
*/
void* clientThread(void* arg) {
    ClientThreadArgs* args = (ClientThreadArgs*)arg;
    if (args == NULL) return NULL;

    ServerState* server = args->server;
    int slotIndex = args->slotIndex;
    free(args);

    //int clientFD; 
    char clientIP[IP_ADDRESS_LENGTH];

    pthread_mutex_lock(&server->clientsLock);
    //clientFD = server->clients[slotIndex].socketFD;
    strncpy(clientIP, server->clients[slotIndex].ipAddress, IP_ADDRESS_LENGTH - 1);
    clientIP[IP_ADDRESS_LENGTH - 1] = '\0';
    pthread_mutex_unlock(&server->clientsLock);
    return NULL;
}

/*
* Function   : broadcastThread
* Desctiption:
*   .
* Parameters :
*   void* arg - Pointer to master server state.
* Returns    : 
*   NULL.
*/
void* broadcastThread(void* arg) {
    ServerState* server = (ServerState*)arg;
    if (server == NULL) return NULL;

    Envelope leaving;
    while (deleteMessage(&server->broadcastQueue, &leaving, server)) {
        pthread_mutex_lock(&server->clientsLock);
        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (server->clients[i].isActive && server->clients[i].socketFD >= 0) {
                sendEnvelope(server->clients[i].socketFD, &leaving);
            }
        }
        pthread_mutex_unlock(&server->clientsLock);
    }
    return NULL;
}

/*
* Function   : makeQueue
* Desctiption:
*   Initializes the MessageQueue and mutex.
* Parameters :
*   MessageQueue* queue - Pointer to MessageQueue.
* Returns    : 
*   void - End if queue not there.
*/
void makeQueue(MessageQueue* queue) {
    if (queue == NULL) return;

    queue->head = NULL;
    queue->tail = NULL;
    pthread_mutex_init(&queue->queueLock, NULL);
    pthread_cond_init(&queue->hasMessages, NULL);
}

/*
* Function   : queueMessage
* Desctiption:
*   Adds a message to the MessageQueue.
* Parameters :
*   MessageQueue* queue       - Pointer to MessageQueue.
*   const Envelope* envelope  - Envelope to enqueue.
* Returns    : 
*   void - End if queue or envelope not there, or malloc fail.
*/
void queueMessage(MessageQueue* queue, const Envelope* envelope) {
    if (queue == NULL || envelope == NULL) return;

    Message* node = (Message*)malloc(sizeof(Message));
    if (node == NULL) return;

    node->envelope = *envelope;
    node->next = NULL;

    pthread_mutex_lock(&queue->queueLock);
    if (queue->tail == NULL) {
        queue->head = node;
        queue->tail = node;
    } else {
        queue->tail->next = node;
        queue->tail = node;
    }
    pthread_cond_signal(&queue->hasMessages);
    pthread_mutex_unlock(&queue->queueLock);
}

/*
* Function   : deleteMessage
* Desctiption:
*   Deletes a message from the MessageQueue.
* Parameters :
*   MessageQueue* queue       - Pointer to MessageQueue.
*   Envelope* envelope        - Destination for popped Envelope.
*   const ServerState* server - 
* Returns    : 
*   int - 1 if envelope dequeued, 0 if shutdown with empty queue.
*/
int deleteMessage(MessageQueue* queue, Envelope* envelope, const ServerState* server) {
    if (queue == NULL || envelope == NULL || server == NULL) return 0;

    pthread_mutex_lock(&queue->queueLock);

    while (queue->head == NULL && !server->isRunning) {
        pthread_cond_wait(&queue->hasMessages, &queue->queueLock);
    }
    if (queue->head == NULL && !server->isRunning) {
        pthread_mutex_unlock(&queue->queueLock);
        return 0;
    } 

    Message* node = queue->head;
    *envelope = node->envelope;
    queue->head = node->next;
    if (queue->head == NULL) queue->tail = NULL;

    free(node);
    pthread_mutex_unlock(&queue->queueLock);
    return 1;
}

/*
* Function   : killQueue
* Desctiption:
*   Kills the MessageQueue and mutex.
* Parameters :
*   MessageQueue* queue - Pointer to MessageQueue.
* Returns    : 
*   void - End if queue not there.
*/
void killQueue(MessageQueue* queue) {
    if (queue == NULL) return;

    pthread_mutex_lock(&queue->queueLock);
    Message* current = queue->head;

    while (current != NULL) {
        Message* next = current->next;
        free(current);
        current = next;
    }

    queue->head = NULL;
    queue->tail = NULL;
    pthread_mutex_unlock(&queue->queueLock);

    pthread_cond_destroy(&queue->hasMessages);
    pthread_mutex_destroy(&queue->queueLock);
}

/*
* Function   : sendEnvelope
* Desctiption:
*   Writes a whole Envelope to a socket.
* Parameters :
*   int socketFD             - Target file descriptor.
*   const Envelope* envelope - Pointer to Envelope to send.
* Returns    : 
*   int - 1 if whole envelope sent, 0 on disconnect/error.
*/
int sendEnvelope(int socketFD, const Envelope* envelope) {
    size_t totalSent = 0;
    size_t length = sizeof(Envelope);
    const char* point = (const char*)envelope;

    if (envelope == NULL || socketFD < 0) return 0;

    while (totalSent < length) {
        ssize_t sent = send(socketFD, point + totalSent, length - totalSent, 0);
        if (sent <= 0) {
            if (errno == EINTR) continue;
            else return 0;
        }
        if (sent == 0) return 0;
        totalSent += (size_t)sent;
    }
    return 1;
}

/*
* Function   : recvEnvelope
* Desctiption:
*   Reads a whole Envelope from a socket.
* Parameters :
*   int socketFD       - Source file descriptor.
*   Envelope* envelope - Envelope to read.
* Returns    : 
*   int - 1 if whole envelope read, 0 on EOF/error.
*/
int recvEnvelope(int socketFD, Envelope* envelope) {
    size_t totalRecv = 0;
    size_t length = sizeof(Envelope);
    char* point = (char*)envelope;

    if (envelope == NULL || socketFD < 0) return 0;

    while (totalRecv < length) {
        ssize_t recieved = recv(socketFD, point + totalRecv, length - totalRecv, 0);
        if (recieved <= 0) {
            if (errno == EINTR) continue;
            else return 0;
        }
        if (recieved == 0) return 0;
        totalRecv += (size_t)recieved;
    }
    return 1;
}