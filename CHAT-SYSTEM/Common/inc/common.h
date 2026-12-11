/*
* File         : common.h
* Project      : Can-We-Talk?
* Programmers  :
*   Alyx Deland, Josh Ducharme-Baribeau, Erik Vankooy
* First Version: 03/12/2026
* Description  :
*   Contains common prototypes and structs.
*/
#ifndef COMMON_H
#define COMMON_H

// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>
// #include <stdbool.h>
// #include <time.h>
// #include <pthread.h>

// #define DEFAULT_PORT 0
#define MAX_CLIENTS 10
#define MAX_USER_NAME 5
#define MAX_MSG_INPUT 80
// #define CHUNK_SIZE 0
// #define IP_ADDR 0
// #define TIMESTAMP 0
// #define FORMATTED_LINE 0
//Placeholder values


// Structs
//a message envelope that must be packed or unpacked before sending or after receiving a message
typedef struct Envelope{
    char senderIP[16];
    char senderName[MAX_USER_NAME + 1];
    char rawMessage[MAX_MSG_INPUT + 1];
} Envelope;

//pretty message struct which holds the information required for displaying a message
typedef struct PrettyMessage{
    char senderIP[16];
    char senderName[MAX_USER_NAME + 1];
    char messageLine1[MAX_MSG_INPUT + 1];
    char messageLine2[MAX_MSG_INPUT + 1]; //can't be more than 40 chars in theory, but allowing for 80 for consistency
    char timestamp[9]; //HH:MM:SS
} PrettyMessage;



#endif