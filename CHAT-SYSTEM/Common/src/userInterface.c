
#include <stdio.h>

#include "../../Common/inc/common.h"

//functions

/* 
 * FUNCTION:    displayMessage
 * DESCRIPTION: Displays a formatted message in the chat window from the info in the PrettyMessage struct.
 * 
 * PARAMETERS:  PrettyMessage* prettyMessage - a pointer to the information used to format and display to the UI
 *
 * 
 * RETURNS: void
 */
void displayMessage(PrettyMessage* prettyMessage)
{

    printf("IP: %s\n", prettyMessage->displayIP);//placeholder stub
    return; //placeholder return for compiling
    //ncurses stuff

}

