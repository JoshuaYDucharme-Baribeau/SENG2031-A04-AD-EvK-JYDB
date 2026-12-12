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
* Function   : 
* Desctiption:
*   
* Parameters :
*   ServerState* server - 
*   int port            -
* Returns    : 
*   int - 
*/
int startupServer(ServerState* server, int port) {

}

/*
* Function   : 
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
* Function   : 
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
* Function   : 
* Desctiption:
*   
* Parameters :
*   ServerState* server   - 
*   int clientFD          - 
*   const char* ipAddress -
* Returns    : 
*   int - 
*/
int addNewClient(ServerState* server, int clientFD, const char* ipAddress) {

}

/*
* Function   : 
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
* Function   : 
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
* Function   : 
* Desctiption:
*   
* Parameters :
*   MessageQueue* queue - 
*   Envelope* envelope  -
* Returns    : 
*   
*/
void queueMessage(MessageQueue* queue, const Envelope* envelope) {

}

/*
* Function   : 
* Desctiption:
*   
* Parameters :
*   MessageQueue* queue       - 
*   Envelope* envelope        -
*   const ServerState* server - 
* Returns    : 
*   int - 
*/
int deleteMessage(MessageQueue* queue, Envelope* envelope, const ServerState* server) {

}

/*
* Function   : 
* Desctiption:
*   
* Parameters :
*   MessageQueue* queue - 
* Returns    : 
*   
*/
void killQueue(MessageQueue* queue) {

}