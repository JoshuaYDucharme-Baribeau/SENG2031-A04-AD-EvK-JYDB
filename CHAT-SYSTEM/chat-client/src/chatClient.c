#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <ncurses.h>
#include <strings.h>

#include "chatClient.h"

void print_usage(const char* prog_name)
{
    printf("Usage: %s -user<name> -server<host_or_ip>\n", prog_name);
    printf("  -user<name>    Username (1 to %d characters)\n", MAX_USER_NAME);
    printf("  -server<host>  Server hostname or IP address\n");
}

int parse_args(int argc, char* argv[], char* user_name, char* server_host)
{
    int i;

    user_name[0] = '\0';
    server_host[0] = '\0';

    for (i = 1; i < argc; i++)
    {
        if (strncmp(argv[i], "-user", 5) == 0)
        {
            if (argv[i][5] != '\0')
            {
                strncpy(user_name, &argv[i][5], MAX_USER_NAME);
                user_name[MAX_USER_NAME] = '\0';
            }
            else if (i + 1 < argc)
            {
                i++;
                strncpy(user_name, argv[i], MAX_USER_NAME);
                user_name[MAX_USER_NAME] = '\0';
            }
            else
            {
                printf("Error: missing value after -user\n");
                return 0;
            }
        }
        else if (strncmp(argv[i], "-server", 7) == 0)
        {
            if (argv[i][7] != '\0')
            {
                strncpy(server_host, &argv[i][7], 255);
                server_host[255] = '\0';
            }
            else if (i + 1 < argc)
            {
                i++;
                strncpy(server_host, argv[i], 255);
                server_host[255] = '\0';
            }
            else
            {
                printf("Error: missing value after -server\n");
                return 0;
            }
        }
        else
        {
            printf("Error: unknown argument '%s'\n", argv[i]);
            return 0;
        }
    }

    if (user_name[0] == '\0' || server_host[0] == '\0')
    {
        printf("Error: both -user and -server are required.\n");
        return 0;
    }

    return 1;
}

int connect_to_server(ClientState* state)
{
    int sock_fd = -1;
    struct hostent* server_info = NULL;
    struct sockaddr_in server_addr;

    if (state == NULL)
    {
        return 0;
    }

    state->socketID = -1;
    state->isConnected = false;

    server_info = gethostbyname(state->serverHost);
    if (server_info == NULL)
    {
        printf("Error: could not resolve server '%s'\n", state->serverHost);
        return 0;
    }

    sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0)
    {
        perror("Error creating socket");
        return 0;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons((uint16_t)state->serverPort);
    memcpy(&server_addr.sin_addr.s_addr, server_info->h_addr, (size_t)server_info->h_length);

    if (connect(sock_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0)
    {
        perror("Error connecting to server");
        close(sock_fd);
        return 0;
    }

    state->socketID = sock_fd;
    state->isConnected = true;
    return 1;
}

//helper function to find this client's ip address
static int get_client_ip(int socket_fd, char* client_ip)
{
    //store the local socket
    struct sockaddr_in local_address;
    //store the length/size of the local socket address
    socklen_t address_length = sizeof(local_address);

    //find the ip of the socket in the non-human readable format
    if (getsockname(socket_fd, (struct sockaddr*)&local_address, &address_length) < 0)
    {
        return 0;
    }

    //convert this client's IP address to a readable format and store it in client_ip 
    if (inet_ntop(AF_INET, &local_address.sin_addr, client_ip, IP_ADDRESS_LENGTH) == NULL)
    {
        return 0;
    }

    return 1;
}

//function that sends a packet (in our case an envelope)
static int sendPacket(int socket_fd, const void* data, size_t data_length)
{
    const char* bytes = data;
    size_t bytes_sent = 0;

    //send one byte at a time
    while (bytes_sent < data_length)
    {
        ssize_t result = send(socket_fd, bytes + bytes_sent, data_length - bytes_sent, MSG_NOSIGNAL);
        
        //if -1 an error occurred
        if (result < 0)
        {
            //if the error was caused by an interruption
            if (errno == EINTR)
            {
                //skip the loop to retry sending the same byte
                continue;
            }
            return 0;
        }

        //if no bytes were sent
        if (result == 0)
        {
            //rreturn 0 to indicate failure
            return 0;
        }

        //increase the amount of bytes sent by the result of the send operation
        bytes_sent += (size_t)result;
    }

    return 1;
}

//send a message (one envelope if the message was 40 chars or less, or two envolopes if more than 40 chars)
static int send_message_to_server(ClientState* client, char* sender_ip, char* raw_message)
{
    //array of envelopes
    Envelope envelopes[MAX_ENVELOPE_CHUNKS];
    int envelope_count;

    //determine if there is more than one envelope required and put them in the envelope array
    envelope_count = splitMessageIntoEnvelopes(envelopes, sender_ip, client->userID, raw_message);
    
    //if none, nothing to send
    if (envelope_count == 0)
    {
        return 0;
    }

    //for each envelope
    for (int i = 0; i < envelope_count; i++)
    {
        //send to the server
        if (!sendPacket(client->socketID, &envelopes[i], sizeof(envelopes[i])))
        {
            return 0;
        }
    }

    //success
    return 1;
}

int main(int argc, char* argv[])
{
    ClientState client;
    char client_ip[IP_ADDRESS_LENGTH];

    memset(&client, 0, sizeof(client));
    client.serverPort = DEFAULT_PORT;
    client.socketID = -1;
    client.isConnected = false;

    if (!parse_args(argc, argv, client.userID, client.serverHost))
    {
        print_usage(argv[0]);
        return 1;
    }

    //remove the '!' for testing the client without connecting to the server 
    if (!connect_to_server(&client))
    {
        return 1;
    }

    //get the ip address from the helper function and store it in client_ip
    if (!get_client_ip(client.socketID, client_ip))
    {
        perror("Error getting local client IP");
        close(client.socketID);
        return 1;
    }

    //initialize the UI

    WINDOW *chat_window, *msgbox_window;
    
    //set up for the ncurrses windows
    initscr();
    cbreak();
    noecho();
    refresh();
    int shouldBlank = 0;

    
    //output area 
    int msg_startx = 1;
    int msg_width = MAX_OUTPUT_CHARS_DISPLAYED + 2; //room for 78 chars plus 2 for the borders on the ends
    int msg_starty = 0;
    int msg_height = MAX_OUTPUT_LINES_DISPLAYED + 2; //2 border lines

    //input area
    int chat_startx = 1;
    int chat_width = MAX_OUTPUT_CHARS_DISPLAYED + 4; //room for 80 chars plus 2 for the borders on the ends
    int chat_starty = msg_height;
    int chat_height = LINES - chat_starty;
    
    char char_buf[UI_CHAT_BUFFER];
    

    msgbox_window = create_newwin(msg_height, msg_width, msg_starty, msg_startx);
    scrollok(msgbox_window, TRUE);
    chat_window = create_newwin(chat_height, chat_width, chat_starty, chat_startx);
    scrollok(chat_window, TRUE);

    //UI initialization complete

    //allow the user to enter messages until the client types ">>bye<<"
    // while(true)
    // {
        
    // }

    //temporary loop to test until there is a proper way to check for the >>bye<< input
    for(int i=0; i<5; i++)
    {
        input_window(chat_window, char_buf);
        //if the buffer isn't empty, try sending the buffer. If the sending is a failure:
        if (char_buf[0] != '\0' && !send_message_to_server(&client, client_ip, char_buf))
        {
            //get the error
            int send_error = errno;
            //close the windows
            destroy_win(chat_window);
            destroy_win(msgbox_window);
            endwin();
            //close the socket
            close(client.socketID);
            //print the error
            errno = send_error;
            perror("Error sending message");
            return 1;
        }
        //only display the message if it was successfully sent
        display_win(msgbox_window, char_buf, i, shouldBlank);
    }
    /* tell the user that the 5 messages are done ... */
    shouldBlank = 1;
    sprintf(char_buf,"Messaging is complete ... destroying window in 5 seconds");
    display_win(msgbox_window, char_buf, 0, shouldBlank);

    sleep(5);                   /* to get a delay */

    destroy_win(chat_window);
    destroy_win(msgbox_window);
    endwin();

    printf("Connected '%s' to %s:%d (socket %d)\n",
        client.userID, client.serverHost, client.serverPort, client.socketID);

    close(client.socketID);
    client.isConnected = false;
    return 0;
}