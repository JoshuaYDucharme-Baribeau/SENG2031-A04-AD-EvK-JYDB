
#include <stdio.h>

#include <ncurses.h>
#include <strings.h>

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
WINDOW* create_newwin(int height, int width, int starty, int startx)
{       
  WINDOW *local_win;
     
  local_win = newwin(height, width, starty, startx);
  box(local_win, 0, 0);               /* draw a box */
  wmove(local_win, 1, 1);             /* position cursor at top */
  wrefresh(local_win);     
  return local_win;
}


void input_window(WINDOW *win, char* rawMessage)
{
    int length = 0;
    int ch;
    int maxRow, maxCol, row = 1, col = 0;


    blankWin(win);
    getmaxyx(win, maxRow, maxCol);
    bzero(rawMessage, UI_CHAT_BUFFER);
    wmove(win, 1, 1);

    //while input is not a newline
    while ((ch = wgetch(win)) != '\n')
    {
        //if the length of the message is full 
        if (length >= MAX_FULL_MESSAGE_LENGTH)
        {
            continue;
        }

        //the rawMessage's newest character in the array is the input
        rawMessage[length] = (char)ch;
        if (col++ < (maxCol - 2))
        {
            wprintw(win, "%c", rawMessage[length]);
        }
        else
        {
            col = 1;
            if (row == (maxRow - 2))
            {
                scroll(win);                    // go up one line 
                row = maxRow-2;                 // stay at the last line 
                wmove(win, row, col);           // move cursor to the beginning 
                wclrtoeol(win);                 // clear from cursor to eol 
                box(win, 0, 0);                 // draw the box again
            }
            else
            {
                row++;
                wmove(win, row, col);           /* move cursor to the beginning */
                wrefresh(win);
                wprintw(win, "%c", rawMessage[length]);    /* display the char recv'd */
            }
        }
        length++;
    }

    rawMessage[length] = '\0';
}




//helper ncurses functions

void display_win(WINDOW *win, char *rawMessage, int whichRow, int shouldBlank)
{
    if(shouldBlank == 1) blankWin(win);                /* make it a clean window */
    wmove(win, (whichRow+1), 1);                       /* position cusor at approp row */
    wprintw(win, rawMessage);
    wrefresh(win);
} /* display_win */
     
void destroy_win(WINDOW *win)
{
    delwin(win);
}  /* destory_win */
     

void blankWin(WINDOW *win)
{
    int i;
    int maxRow, maxCol;
        
    getmaxyx(win, maxRow, maxCol);
    for (i = 1; i < maxCol-2; i++)  
    {
    wmove(win, i, 1);
    refresh();
    wclrtoeol(win);
    wrefresh(win);
    }
    box(win, 0, 0);             /* draw the box again */
    wrefresh(win);
}
