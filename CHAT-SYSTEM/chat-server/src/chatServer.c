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

int main(int argc, char* argv[])
{
    return 0;
}
