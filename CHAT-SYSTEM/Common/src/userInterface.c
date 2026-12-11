//



//functions


/* 
 * FUNCTION:    buildIncomingPrettyMessage
 * DESCRIPTION: Builds a formatted string from passed arguments to display in the chat.
 *              Calls a helper to determine where the message must be split to display accross two lines (if needed)
 *              The message also shows the time the client received the message and direction (<<)
 *              NB upon successful receipt, the calling thread should communicate to the sender the
 *              time that the receiver received the message as a char* "HH:MM:SS"
 * 
 * PARAMETERS:  char* rawMessage - the full unaltered message of up to 80 chars to display
 *              char* senderIP - the IP address of the sender
 *              char* senderName - the name of the user sending the message
 * 
 * RETURNS:     char* prettyMessage - char formatted message to display
 */


/* 
 * FUNCTION:    displayMessage
 * DESCRIPTION: Displays a formatted message in the chat window from the info in the PrettyMessage struct.
 * 
 * PARAMETERS:  PrettyMessage* prettyMessage - a pointer to the formatted message information to display to the UI
 *
 * 
 * RETURNS: void
 */



/* 
 * FUNCTION:    buildOutgoingPrettyMessage
 * DESCRIPTION: Builds a formatted string from passed arguments to display in the chat.
 *              Calls a helper to determine where the message must be split to display accross two lines
 *              The messagebubble also shows the time the client received the message and direction (>>)
 *              IMPORTANT DISTINCTION: the timestamp must show the time the recipient received the message
 *              AS SUCH this method must only be called upon when the message was successfully received
 *  
 * PARAMETERS:  char* rawMessage - the full unaltered message to display
 *              char* senderIP - the IP address of the sender
 *              char* senderName - the name of the user sending the message
 *              char* receiptTime - the time the recipient received the message formatted as "HH:MM:SS"
 * 
 * RETURNS:     char* prettyMessage - the 80 char message (+ adtl spaces) to display
 */



/* 
 * FUNCTION:    determineSplitMessage
 * DESCRIPTION: Determines where in a message longer than 40 chars that a newline should be inserted
 * 
 * PARAMETERS:  char* rawMessage - the full unaltered message of up to 80 chars to send or receive
 *
 * 
 * RETURNS: INT ixSplit - the index of the rawMessage where a newline must be inserted and a new formatted display begins in the window 
 */