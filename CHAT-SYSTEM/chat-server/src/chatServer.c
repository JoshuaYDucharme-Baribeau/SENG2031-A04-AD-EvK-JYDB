/*
* File         : chatServer.c
* Project      : Can-We-Talk?
* Programmers  :
*   Alyx Deland, Josh Ducharme-Baribeau, Erik Vankooy
* First Version: 03/12/2026
* Description  :
*   Main source for chat server.
*/

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include "../inc/chatServer.h"

static ServerState* serverRef = NULL;

/*
* Function   : handleSignal
* Desctiption:
*   Signal handler for graceful termination.
* Parameters :
*   int sigNum - Recieved signal
* Returns    : None
*/
static void handleSignal(int sigNum) {
    (void)sigNum;
    if (serverRef != NULL) {
        serverRef->isRunning = 0;
        if (serverRef->serverSocketFD >= 0) {
            close(serverRef->serverSocketFD);
            serverRef->serverSocketFD = -1;
        }
    }
}

int main(int argc, char* argv[]) {
    int port = DEFAULT_PORT;
    ServerState server;

    if (argc == 2) {
        port = atoi(argv[1]);
        if (port <= 1023 || port > 65535) {
            fprintf(stderr, "Usage: %s [port (1024-65535)]\n", argv[0]);
            return EXIT_FAILURE;
        }
    } else if (argc > 2) {
        fprintf(stderr, "Usage: %s [port (1024-65535)]\n", argv[0]);
        return EXIT_FAILURE;
    }

    struct sigaction sa;
    sa.sa_handler = handleSignal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sa.sa_restorer = NULL;
    
    sigaction(SIGHUP, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    signal(SIGPIPE, SIG_IGN);

    if (startupServer(&server, port) != 0) {
        return EXIT_FAILURE;
    }

    serverRef = &server;
    runningServer(&server);
    serverRef = NULL;

    killServer(&server);
    return EXIT_SUCCESS;
}
