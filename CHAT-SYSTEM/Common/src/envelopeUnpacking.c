/*
 * FILE         : envelopeUnpacking.c
 * PROJECT      : Can We Talk, SENG2031 A04
 * PROGRAMMERS  : A Deland, J Ducharme-Baribeau, E vanKooy
 * FIRST VERSION: 03/12/2026
 * DESCRIPTION  : supporting functions for packing and unpacking envelopes
 * 
 * 
 */

#include <time.h>
#include <string.h>

#include "../../Common/inc/common.h"

//the next messageID for an envelope, starts at 1 because id 0 and lower should be invalid
static int nextMessageId = 1;


/*
 * FUNCTION:    splitMessageIntoEnvelopes
 * DESCRIPTION: Splits a message into multipleenvelopes for sending.
 * PARAMETERS:  Envelope envelopes[MAX_ENVELOPE_CHUNKS] - array of envelope structs to that will be filled and sent
 *              char* senderIP - the IP address of the sender
 *              char* senderName - the name of the sender
 *              char* rawMessage - the raw message to split
 * RETURNS:     int - the number of envelopes created
 */
int splitMessageIntoEnvelopes(Envelope envelopes[MAX_ENVELOPE_CHUNKS],
                              char* senderIP,
                              char* senderName,
                              char* rawMessage)
{
    int messageLength;
    int chunkCount;
    int i;
    int chunkLength;
    int messageId;

    //check for missing information
    if (envelopes == NULL || senderIP == NULL || senderName == NULL ||
        rawMessage == NULL)
    {
        return 0; //error, missing info
    }

    messageLength = (int)strlen(rawMessage);
    if (messageLength > MAX_FULL_MESSAGE_LENGTH)
    {
        return 0; //error, message too long
    }

    //set the size of the array of envelopes to 0 and calculate the number of chunks needed
    memset(envelopes, 0, sizeof(Envelope) * MAX_ENVELOPE_CHUNKS);
    chunkCount = (messageLength + CHUNK_SIZE - 1) / CHUNK_SIZE;
    //if the empty message, se it to one to send an empty message (should be validated before this)
    if (chunkCount == 0)
    {
        chunkCount = 1;
    }

    //increase the global variable of the next message 
    messageId = nextMessageId++;

    //loop through the amount of chunks and fill the envelopes with info
    for (i = 0; i < chunkCount; i++)
    {
        // chunklength is the message length less the amount of chunks already sent
        chunkLength = messageLength - (i * CHUNK_SIZE);
        // but is 40 if there is another chunk to send after
        if (chunkLength > CHUNK_SIZE)
        {
            chunkLength = CHUNK_SIZE;
        }

        //copy the information of the chunk into an envelope of index i
        strncpy(envelopes[i].senderIP, senderIP, IP_ADDRESS_LENGTH - 1);
        strncpy(envelopes[i].senderName, senderName, MAX_USER_NAME - 1);
        strncpy(envelopes[i].rawMessage, rawMessage + (i * CHUNK_SIZE), (size_t)chunkLength);
        envelopes[i].rawMessage[chunkLength] = '\0';
        envelopes[i].messageId = messageId;
        envelopes[i].chunkIndex = (int)i;
        envelopes[i].chunkCount = (int)chunkCount;
    }

    return chunkCount;
}

//function reassembles chunks of envelopes into a single message for display
/*
 * FUNCTION:    reassembleEnvelopeChunks
 * DESCRIPTION: Reassembles chunks of envelopes into a single message for display.
 * PARAMETERS:  Envelope envelopes[] - array of envelope structs to that is being received
 *              int envelopeCount - the number of envelopes in the array
 *              char* rawMessage - the raw message to fill with the reassembled message
 *              int rawMessageSize - the size of the rawMessage buffer
 * RETURNS:     int - the length of the reassembled message, or 0 if error
 */
int reassembleEnvelopeChunks(Envelope envelopes[],
                             int envelopeCount,
                             char* rawMessage,
                             int rawMessageSize)
{
    int i;
    int outputLength = 0;
    //initialize the rawMessage to empty string
    rawMessage[0] = '\0';

    //if missing info or invalid info, return 0
    if (envelopes == NULL || rawMessage == NULL || rawMessageSize < 2 ||
        envelopeCount == 0 || envelopeCount > MAX_ENVELOPE_CHUNKS)
    {
        return 0;
    }

    //if the message id is invalid, return 0
    if (envelopes[0].messageId <= 0)
    {
        return 0;
    }

    //for each envelope
    for (i = 0; i < envelopeCount; i++)
    {
        int chunkLength;
        Envelope* envelope = NULL;
        int j;

        //check each envelope to find the one with the correct chunk index and message id
        for (j = 0; j < envelopeCount; j++)
        {
            //if the chunk index and the id match
            if (envelopes[j].chunkIndex == i &&
                envelopes[j].messageId == envelopes[0].messageId)
            {
                //add this envelope to the reassembled message
                envelope = &envelopes[j];
                break;
            }
        }
        
        //if hte enveope is empty or the number of chunks doesn't match the number of emvelopes
        if (envelope == NULL || envelope->chunkCount != envelopeCount)
        {
            //empty the mesage and return 0 
            rawMessage[0] = '\0';
            return 0;
        }

        chunkLength = (int)strlen(envelope->rawMessage);
        //if the chunk is larger than 40 or the chunk plus the remaining output is larger than 80
        if (chunkLength > CHUNK_SIZE ||
            outputLength + chunkLength >= rawMessageSize)
        {
            //something is wrong, empty the message and return 0
            rawMessage[0] = '\0';
            return 0;
        }

        //copy up to 40 chars of rawmessage from the envelope to the the rawmessage we are reassembling 
        memcpy(rawMessage + outputLength, envelope->rawMessage, chunkLength);
        //move the outputLength destination along by the size of the chunk
        outputLength += chunkLength;
        //terminate the rawmessage in case this is the last envelope of the array
        rawMessage[outputLength] = '\0';
    }

    //if the output length is longer than 80
    if (outputLength > MAX_FULL_MESSAGE_LENGTH)
    {
        //error happened
        rawMessage[0] = '\0';
        return 0;
    }

    return outputLength;
}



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
 *              char* thisClientIP - the IP address of the calling client to determine if the message is incoming or outgoing   
 *              char* thisClientName - the name of the calling client to determine if the message is incoming or outgoing
 * 
 * RETURNS:     PrettyMessage prettyMessage - struct of a formattable message to display
 */
PrettyMessage buildPrettyMessage(Envelope* envelope, char* receiptTime, char* thisClientIP, char* thisClientName)
{
    PrettyMessage prettyMessage;
    //initialize at 0 in case ofremaining data from the previous prettyMessage
    memset(&prettyMessage, 0, sizeof(prettyMessage));
    
    if (envelope == NULL || thisClientIP == NULL || thisClientName == NULL)
    {
        //empty the prettyMessage 
        memset(&prettyMessage, 0, sizeof(PrettyMessage));

        //check for error upon returning an empty prettyMessage
        return prettyMessage;
    }

    if (receiptTime != NULL)
    {
        strncpy(prettyMessage.receiptTime,
                receiptTime,
                sizeof(prettyMessage.receiptTime) - 1);
        prettyMessage.receiptTime[sizeof(prettyMessage.receiptTime) - 1] = '\0';
    }
    
    //get pretty versions of the IP of the client and the sender
    char prettyClientIP[IP_ADDRESS_LENGTH];
    char prettySenderIP[IP_ADDRESS_LENGTH];

    getPrettyIP(thisClientIP, prettyClientIP, sizeof(prettyClientIP));
    getPrettyIP(envelope->senderIP, prettySenderIP, sizeof(prettySenderIP));


    //determine the the IP, Name and direction to display and put it in the prettyMessage struct
    //if the senderName is the same as thisClientName, building an outgoing message
    if(strcmp(envelope->senderName, thisClientName) == 0)
    {
        //set the pretty message to display thisClientIP and name and the direction as outgoing
        strncpy(prettyMessage.displayIP, prettyClientIP, sizeof(prettyMessage.displayIP) - 1);
        strncpy(prettyMessage.displayName, thisClientName, sizeof(prettyMessage.displayName) - 1);
        strncpy(prettyMessage.direction, ">>", sizeof(prettyMessage.direction));
    }
    //else we are building an incoming message
    else
    {
        //set the pretty message to display the sender's IP and name
        strncpy(prettyMessage.displayIP, prettySenderIP, sizeof(prettyMessage.displayIP) - 1);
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
        int line2Start = (int)splitIndex;
        if (envelope->rawMessage[line2Start] == ' ' ||
            envelope->rawMessage[line2Start] == '\n' ||
            envelope->rawMessage[line2Start] == '\r')
        {
            line2Start++;
        }
        strncpy(prettyMessage.messageLine2,
                envelope->rawMessage + line2Start,
                sizeof(prettyMessage.messageLine2) - 1);
        prettyMessage.messageLine2[sizeof(prettyMessage.messageLine2) - 1] = '\0'; // null-terminate
    } 
    else
    {
        prettyMessage.messageLine2[0] = '\0'; // no second line
    }

    //since messages are broadcast to everyone, the sender will receive its own message and display it as outgoing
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
    int messageLength;

    if (rawMessage == NULL)
    {
        return 0;
    }

    messageLength = (int)strlen(rawMessage);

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

/* 
 * FUNCTION:    getPrettyIP
 * DESCRIPTION: copies an IP address into a buffer for a pretty version padded bby zeroes
 * 
 * PARAMETERS:  const char* sourceIP - source from which to extract the IP address octets
 *              const char* prettyIP - buffer in which to store the IP address in pretty XXX.XXX.XXX.XXX format
 *
 * 
 * RETURNS:     nothing 
 */
void getPrettyIP(const char* sourceIP, char* prettyIP, size_t prettyIPSize)
{
    int octetA = 0;
    int octetB = 0;
    int octetC = 0;
    int octetD = 0;
    
    if (prettyIP == NULL || prettyIPSize == 0)
    {
        return;
    }
    
    prettyIP[0] = '\0';
    
    if(sourceIP != NULL)
    {
        //extract the ints and validate
        if(sscanf(sourceIP, "%d.%d.%d.%d", &octetA, &octetB, &octetC, &octetD) == 4 )
        {
            //if invalid ip, set it to zeros so the message can still be displayed but the ip invalid
            if (octetA < 0 || octetA > 255 ||
                octetB < 0 || octetB > 255 ||
                octetC < 0 || octetC > 255 ||
                octetD < 0 || octetD > 255
            )
            {
                octetA = 0;
                octetB = 0;
                octetC = 0;
                octetD = 0;
            }
        }
    }

    //pad with 0's to three chars and (allows IPs to print as xxx.xxx.xxx.xxx)
    snprintf(prettyIP, prettyIPSize, "%03d.%03d.%03d.%03d", octetA, octetB, octetC, octetD);

    return;
}