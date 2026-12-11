
#include <stdio.h>

#include <ncurses.h>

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

//draw a chat window 
//  call instructions: store the return value as a window
//  we will make a message window and a chat window, so call twice and store both 
WINDOW *create_newwin(int height, int width, int starty, int startx)
{       
  WINDOW *local_win;
     
  local_win = newwin(height, width, starty, startx);
  box(local_win, 0, 0);               /* draw a box */
  wmove(local_win, 1, 1);             /* position cursor at top */
  wrefresh(local_win);     
  return local_win;
}


