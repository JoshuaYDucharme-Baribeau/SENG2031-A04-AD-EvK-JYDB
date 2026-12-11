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
#define MAX_USER_NAME 6
#define MAX_MSG_INPUT 81
#define IP_ADDRESS_LENGTH 17
#define MSG_DIRECTION_LENGTH 3
// #define CHUNK_SIZE 0
// #define IP_ADDR 0
// #define TIMESTAMP 0
// #define FORMATTED_LINE 0
//Placeholder values


// Structs
//a message envelope that must be packed or unpacked before sending or after receiving a message
typedef struct Envelope{
    char senderIP[IP_ADDRESS_LENGTH];
    char senderName[MAX_USER_NAME];
    char receiverIP[IP_ADDRESS_LENGTH];
    char rawMessage[MAX_MSG_INPUT];
} Envelope;

//pretty message struct which holds the information required for displaying a message
typedef struct PrettyMessage{
    char displayIP[IP_ADDRESS_LENGTH];
    char displayName[MAX_USER_NAME];
    char direction[MSG_DIRECTION_LENGTH]; //<< for incoming, >> for outgoing
    char messageLine1[MAX_MSG_INPUT];
    char messageLine2[MAX_MSG_INPUT]; //can't be more than 40 chars in theory, but allowing for 80 for consistency
    char receiptTime[9]; //HH:MM:SS
} PrettyMessage;


//prototypes for envelope unpacking and packing
PrettyMessage buildIncomingPrettyMessage(char* rawMessage, char* senderIP, char* senderName);
PrettyMessage buildOutgoingPrettyMessage(char* rawMessage, char* senderIP, char* senderName, char* receiptTime);

int determineSplitMessage(char* rawMessage);

//prototypes for user interface

void displayMessage(PrettyMessage* prettyMessage, int receiverIP);

#endif