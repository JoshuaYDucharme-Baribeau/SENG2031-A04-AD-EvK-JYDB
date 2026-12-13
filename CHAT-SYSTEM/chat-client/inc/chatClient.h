/*
- File         : chatClient.h
- Project      : Can-We-Talk?
- Programmers  :
-   Alyx Deland, Josh Ducharme-Baribeau, Erik Vankooy
- First Version: 03/12/2026
- Description  :
-   Contains prototypes and structs for chat client.
*/
#ifndef CHAT_CLIENT_H
#define CHAT_CLIENT_H

#include <pthread.h>
#include <stdbool.h>

#include "common.h"
#include "userInterface.h"

typedef struct ClientState {
    char userID[MAX_USER_NAME];
    char clientIP[IP_ADDRESS_LENGTH];
    char serverHost[256];
    int serverPort;
    int socketID;
    bool isConnected;
    pthread_t recvThreadID;
    WINDOW* msgWin;
    WINDOW* chatWin;
    int nextOutputRow;
    pthread_mutex_t uiLock;
} ClientState;

/*
- FUNCTION:    print_usage
- DESCRIPTION: Prints out how to actually run the client if someone messes up the flags.
- PARAMETERS:  const char* prog_name - whatever the executable was called as (argv[0])
- RETURNS:     void
 */
void print_usage(const char* prog_name);

/*
- FUNCTION:    parse_args
- DESCRIPTION: Grabs the -user and -server flags off the command line so we know who we are and where we're connecting.
- PARAMETERS:  int argc - number of command line args passed in
-              char* argv[] - the actual command line strings
-              char* user_name - buffer to dump the parsed username into
-              char* server_host - buffer to dump the server host or IP into
- RETURNS:     int - 1 if everything parsed fine, 0 if something was missing or invalid
 */
int parse_args(int argc, char* argv[], char* user_name, char* server_host);

/*
- FUNCTION:    connect_to_server
- DESCRIPTION: Resolves the server hostname, opens a TCP socket, and hooks us up to the server.
- PARAMETERS:  ClientState* state - pointer to our client state struct holding host, port, and socket info
- RETURNS:     int - 1 if we connected, 0 if DNS, socket, or connect bailed out
 */
int connect_to_server(ClientState* state);

/*
- FUNCTION:    send_chat_message
- DESCRIPTION: Chops a raw chat message into Envelopes and blasts them over the socket to the server.
- PARAMETERS:  ClientState* state - pointer to our active client state
-              const char* local_ip - our local IP string (falls back to 127.0.0.1 if empty)
-              const char* msg_text - the actual text we want to send
- RETURNS:     int - 1 if all chunks went out fine, 0 if something went wrong
 */
int send_chat_message(ClientState* state, const char* local_ip, const char* msg_text);

/*
- FUNCTION:    receive_thread_func
- DESCRIPTION: Background pthread loop that listens for incoming Envelopes, formats them, and hands them to the UI.
- PARAMETERS:  void* arg - void pointer to our ClientState struct
- RETURNS:     void* - always returns NULL when the connection drops or closes
 */
void* receive_thread_func(void* arg);

/*
- FUNCTION:    disconnect_from_server
- DESCRIPTION: Marks us disconnected and closes the socket cleanly.
- PARAMETERS:  ClientState* state - pointer to our client state struct
- RETURNS:     void
 */
void disconnect_from_server(ClientState* state);

#endif