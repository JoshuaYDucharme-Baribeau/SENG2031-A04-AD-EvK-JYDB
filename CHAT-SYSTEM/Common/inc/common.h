/*
* File         : common.h
* Project      : Can-We-Talk?
* Programmers  :
*   Alyx Deland, Josh Ducharme-Baribeau, Erik Vankooy
* First Version: 03/12/2026
* Description  :
*   Contains common prototypes, definitions and structs.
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

#include <ncurses.h>


#define DEFAULT_PORT 1234
//This just needs to be above 1023 otherwise we need to deal with govenrment stuff
#define MAX_CLIENTS 10
#define MAX_USER_NAME 6
#define MAX_MSG_INPUT 81
#define MAX_FULL_MESSAGE_LENGTH 80
#define IP_ADDRESS_LENGTH 17
#define MSG_DIRECTION_LENGTH 3
#define CHUNK_SIZE 40
#define MAX_ENVELOPE_CHUNKS 2
#define TIMESTAMP_LENGTH 9

//UI AND NCURSES DEFINITIONS
#define MAX_OUTPUT_LINES_DISPLAYED 10
#define MAX_OUTPUT_CHARS_DISPLAYED 78
#define UI_CHAT_BUFFER 81



// Structs
//a message envelope that must be packed or unpacked before sending or after receiving a message
typedef struct Envelope{
    char senderIP[IP_ADDRESS_LENGTH];
    char senderName[MAX_USER_NAME];
    char rawMessage[MAX_MSG_INPUT];
    int messageId;
    int chunkIndex;
    int chunkCount;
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

//find where to separate a message into to lines if at all
int determineSplitMessage(char* rawMessage);

//split a message into envelopes for sending
int splitMessageIntoEnvelopes(Envelope envelopes[MAX_ENVELOPE_CHUNKS], char* senderIP,
                              char* senderName,
                              char* rawMessage);

//combine chunks of envelopes into a single message for display
int reassembleEnvelopeChunks(Envelope envelopes[],
                             int envelopeCount,
                             char* rawMessage,
                             int rawMessageSize);

PrettyMessage buildPrettyMessage(Envelope* envelope,
                                 char* receiptTime,
                                 char* thisClientIP,
                                 char* thisClientName);

void getPrettyIP(const char* sourceIP, char* prettyIP, size_t prettyIPSize);

//prototypes for user interface and ncurses

void displayMessage(PrettyMessage* prettyMessage);


WINDOW* create_newwin(int height, int width, int starty, int startx);

void input_window(WINDOW *win, char* word);

void display_win(WINDOW *win, char *word, int whichRow, int shouldBlank);

void destroy_win(WINDOW *win);

void blankWin(WINDOW *win);



#endif