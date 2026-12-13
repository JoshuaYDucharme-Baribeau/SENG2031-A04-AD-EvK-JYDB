/*
 * FILE         : userInterface.c
 * PROJECT      : Can We Talk, SENG2031 A04
 * PROGRAMMERS  : A Deland, J Ducharme-Baribeau, E vanKooy
 * FIRST VERSION: 03/12/2026
 * DESCRIPTION  : user interface functions, including window controls
 * 
 * 
 */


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

/* 
 * FUNCTION:    create_newwin
 * DESCRIPTION: Creates a window within the terminal with the passed parameters.
 *              based on instructor provided Ncurses library samples
 * 
 * PARAMETERS:  int height - height of the window
 *              int width - width of new window
 *              int starty - y position of the new window
 *              int startx x position of the new window
 * RETURNS: WINDOW* - pointer to a new window
 */
WINDOW* create_newwin(int height, int width, int starty, int startx)
{       
  WINDOW *local_win;
     
  local_win = newwin(height, width, starty, startx);
  box(local_win, 0, 0);               /* draw a box */
  wmove(local_win, 1, 1);             /* position cursor at top */
  wrefresh(local_win);     
  return local_win;
}

/* 
 * FUNCTION:    input_window
 * DESCRIPTION: accepts input in a window within the terminal and records it to the passed char pointer.
 *              based on instructor provided Ncurses library samples
 * 
 * PARAMETERS:  WINDOW* win - the window to accept input from
 *              char* rawMessage - the char pointere the input is stored to
 * RETURNS:     nothing
 */
void input_window(WINDOW *win, char* rawMessage)
{
    int length = 0;
    int ch;
    int maxRow, maxCol, row = 1, col = 0;


    //reset the input window to empty and assess the window dimensions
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

/* 
 * FUNCTION:    display_win
 * DESCRIPTION: display window's main functionality.
 *              based on instructor provided Ncurses library samples
 * 
 * PARAMETERS:  WINDOW* win - the window to use as the display
 *              char* rawMessage - the message to display
 *              int which row - the row where the cursor should be
 *              int shouldBlank - flag for whether or not to clear the window contents
 * RETURNS:     nothing
 */
void display_win(WINDOW *win, char *rawMessage, int whichRow, int shouldBlank)
{
    if(shouldBlank == 1) 
    {
        blankWin(win);      /* make it a clean window */
    }
    wmove(win, (whichRow+1), 1);    /* position cusor at approp row */
    wprintw(win, rawMessage);
    wrefresh(win);
}

/* 
 * FUNCTION:    destroy_win
 * DESCRIPTION: deletes a window.
 *              based on instructor provided Ncurses library samples
 * 
 * PARAMETERS:  WINDOW* win - the window to delete/destroy
 *
 * RETURNS:     nothing
 */
void destroy_win(WINDOW *win)
{
    delwin(win);
}
     
/* 
 * FUNCTION:    blankWin
 * DESCRIPTION: Clears contents of a window.
 *              based on instructor provided Ncurses library samples
 * 
 * PARAMETERS:  WINDOW* win - the window to clear
 *
 * RETURNS:     nothing
 */
void blankWin(WINDOW *win)
{
    int i;
    int maxRow, maxCol;
        
    getmaxyx(win, maxRow, maxCol);
    for (i = 1; i < maxRow - 1; i++)
    {
        wmove(win, i, 1);
        refresh();
        wclrtoeol(win);
        wrefresh(win);
    }
    box(win, 0, 0);
    wrefresh(win);
}
