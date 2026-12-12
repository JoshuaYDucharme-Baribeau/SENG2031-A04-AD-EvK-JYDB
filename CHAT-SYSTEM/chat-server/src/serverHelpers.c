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
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "../inc/chatServer.h"

static int sendEnvelope(int socketFD, const Envelope* envelope);
static int recvEnvelope(int socketFD, Envelope* envelope);

/*
* Function   : startupServer
* Desctiption:
*   
* Parameters :
*   ServerState* server - 
*   int port            -
* Returns    : 
*   int - 0 on success, -1 on failure.
*/
int startupServer(ServerState* server, int port) {

}

/*
* Function   : runningServer
* Desctiption:
*   
* Parameters :
*   ServerState* server - 
* Returns    : 
*   
*/
void runningServer(ServerState* server) {

}

/*
* Function   : killServer
* Desctiption:
*   
* Parameters :
*   ServerState* server - 
* Returns    : 
*   
*/
void killServer(ServerState* server) {

}

/*
* Function   : addNewClient
* Desctiption:
*   
* Parameters :
*   ServerState* server   - 
*   int clientFD          - 
*   const char* ipAddress -
* Returns    : 
*   int - Client slot index, or -1 if full.
*/
int addNewClient(ServerState* server, int clientFD, const char* ipAddress) {

}

/*
* Function   : killClient
* Desctiption:
*   
* Parameters :
*   ServerState* server - 
*   int slotIndex       -
* Returns    : 
*   
*/
void killClient(ServerState* server, int slotIndex) {

}

/*
* Function   : makeQueue
* Desctiption:
*   
* Parameters :
*   MessageQueue* queue - 
* Returns    : 
*   
*/
void makeQueue(MessageQueue* queue) {

}

/*
* Function   : queueMessage
* Desctiption:
*   
* Parameters :
*   MessageQueue* queue - 
*   const Envelope* envelope  -
* Returns    : 
*   
*/
void queueMessage(MessageQueue* queue, const Envelope* envelope) {

}

/*
* Function   : deleteMessage
* Desctiption:
*   
* Parameters :
*   MessageQueue* queue       - 
*   Envelope* envelope        -
*   const ServerState* server - 
* Returns    : 
*   int - 1 if envelope dequeued, 0 if shutdown with empty queue.
*/
int deleteMessage(MessageQueue* queue, Envelope* envelope, const ServerState* server) {

}

/*
* Function   : killQueue
* Desctiption:
*   
* Parameters :
*   MessageQueue* queue - 
* Returns    : 
*   
*/
void killQueue(MessageQueue* queue) {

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
static int sendEnvelope(int socketFD, const Envelope* envelope) {

}

/*
* Function   : recvEnvelope
* Desctiption:
*   Reads a whole Envelope from a socket.
* Parameters :
*   int socketFD       - Target file descriptor.
*   Envelope* envelope - Envelope to read.
* Returns    : 
*   int - 1 if whole envelope read, 0 on EOF/error.
*/
static int recvEnvelope(int socketFD, Envelope* envelope) {

}