/*
* File         : chatClient.h
* Project      : Can-We-Talk?
* Programmers  :
*   Alyx Deland, Josh Ducharme-Baribeau, Erik Vankooy
* First Version: 03/12/2026
* Description  :
*   Contains prototypes and structs for chat client.
*/
#ifndef CHAT_CLIENT_H
#define CHAT_CLIENT_H

#include <pthread.h>
#include <stdbool.h>

#include "common.h"
#include "userInterface.h"

typedef struct ClientState {
    char userID[MAX_USER_NAME];
    char serverHost[256];
    int serverPort;
    int socketID;
    bool isConnected;
    pthread_t recvThreadID;
} ClientState;

void print_usage(const char* prog_name);
int parse_args(int argc, char* argv[], char* user_name, char* server_host);
int connect_to_server(ClientState* state);
int send_chat_message(ClientState* state, const char* local_ip, const char* msg_text);
void* receive_thread_func(void* arg);
void disconnect_from_server(ClientState* state);

#endif