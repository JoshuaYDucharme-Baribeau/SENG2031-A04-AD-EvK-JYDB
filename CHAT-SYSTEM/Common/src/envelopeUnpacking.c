

#include <time.h>
#include <string.h>

#include "../../Common/inc/common.h"



/* 
 * FUNCTION:    buildPrettyMessage
 * DESCRIPTION: Builds a PrettyMessage struct from the envelope and time passed arguments to display in the chat.
 *              Calls a helper to determine where the message must be split to display accross two lines (if needed)
 *              The message also shows the time the client received the message and direction (<<)
 *              NB upon successful receipt, the calling thread should communicate to the sender the
 *              time that the receiver received the message as a char* "HH:MM:SS"
 * 
 * PARAMETERS:  Envelope* envelope - a pointer to the envelope struct containing the raw message and sender information
 *              char* receiptTime - the time the recipient received the message formatted as "HH:MM:SS"
 * 
 * RETURNS:     PrettyMessage prettyMessage - struct of a formattable message to display
 */
PrettyMessage buildPrettyMessage(Envelope* envelope, char* receiptTime, char* thisClientIP, char* thisClientName)
{
    PrettyMessage prettyMessage;
    
    if (envelope == NULL || receiptTime == NULL || thisClientIP == NULL || thisClientName == NULL)
    {
        //empty the prettyMessage 
        memset(&prettyMessage, 0, sizeof(PrettyMessage));
        //display an error for debugging
        
        //check for error upon returning an empty prettyMessage
        return prettyMessage;
    }
    
    //determine the the IP, Name and directionto display and put it in the prettyMessage struct
    //if the senderIP is the same as thisClientIP, building an outgoing message
    if(strcmp(envelope->senderIP, thisClientIP) == 0)
    {
        //set the pretty message to display thisClientIP and name and the direction as outgoing
        strncpy(prettyMessage.displayIP, thisClientIP, sizeof(prettyMessage.displayIP) - 1);
        strncpy(prettyMessage.displayName, thisClientName, sizeof(prettyMessage.displayName) - 1);
        strncpy(prettyMessage.direction, ">>", sizeof(prettyMessage.direction));
    }
    //else we are building an incoming message
    else
    {
        //set the pretty message to display the sender's IP and name
        strncpy(prettyMessage.displayIP, envelope->senderIP, sizeof(prettyMessage.displayIP) - 1);
        strncpy(prettyMessage.displayName, envelope->senderName, sizeof(prettyMessage.displayName) - 1);
        strncpy(prettyMessage.direction, "<<", sizeof(prettyMessage.direction));
    }

    //determine where to split the message if it is longer than 40 chars
    int splitIndex = determineSplitMessage(envelope->rawMessage);

    //copy the first part of the message into messageLine1
    strncpy(prettyMessage.messageLine1, envelope->rawMessage, splitIndex);
    prettyMessage.messageLine1[splitIndex] = '\0'; // null-terminate

    //copy the second part of the message into messageLine2 if it exists
    if (splitIndex < (int)(strlen(envelope->rawMessage)))
    {
        strncpy(prettyMessage.messageLine2, envelope->rawMessage + splitIndex, sizeof(prettyMessage.messageLine2) - 1);
        prettyMessage.messageLine2[sizeof(prettyMessage.messageLine2) - 1] = '\0'; // null-terminate
    } 
    else
    {
        prettyMessage.messageLine2[0] = '\0'; // no second line
    }

    // //get the current time for the timestamp
    // time_t now = time(NULL);
    // struct tm *time_received = localtime(&now);
    // strftime(prettyMessage.receiptTime, sizeof(prettyMessage.receiptTime), "%H:%M:%S", time_received);

    //NOTE FOR THE CALLER: when building an inncoming pretty message, send some sort of signal to the sender that the message was received and the time it was received so that the sender can display it in their chat window
    return prettyMessage;
}

/* 
 * FUNCTION:    determineSplitMessage
 * DESCRIPTION: Determines where in a message longer than 40 chars that a newline should be inserted
 * 
 * PARAMETERS:  char* rawMessage - the full unaltered message of up to 80 chars to send or receive
 *
 * 
 * RETURNS: INT ixSplit - the index of the rawMessage where a newline must be inserted and a new formatted display begins in the window 
 */
int determineSplitMessage(char* rawMessage)
{
    int ixSplit = 0;
    int messageLength = strlen(rawMessage);

    //if the message is longer than 40 chars, find a space to split on
    if (messageLength > 40) {
        //start looking for a space from the 40th character backwards
        for (int i = 40; i >= 0; i--) {
            if (rawMessage[i] == ' ' || rawMessage[i] == '\n' || rawMessage[i] == '\r') {
                ixSplit = i;
                break;
            }
        }
        //if no space was found, just split at 40
        if (ixSplit == 0) {
            ixSplit = 40;
        }
    } else {
        //if the message is not longer than 40 chars, no split is needed
        ixSplit = messageLength;
    }

    return ixSplit;
}