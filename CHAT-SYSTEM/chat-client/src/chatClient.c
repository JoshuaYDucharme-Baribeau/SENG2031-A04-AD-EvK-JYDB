/*
- File         : chatClient.c
- Project      : Can-We-Talk?
- Programmers  :
-   Alyx Deland, Josh Ducharme-Baribeau, Erik Vankooy
- First Version: 03/12/2026
- Description  :
-   Main client logic for parsing args, connecting to the server, and sending/receiving chat envelopes.
*/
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
#include <time.h>

#include "../inc/chatClient.h"

/*
- FUNCTION:    print_usage
- DESCRIPTION: Prints out how to actually run the client if someone messes up the flags.
- PARAMETERS:  const char* prog_name - whatever the executable was called as (argv[0])
- RETURNS:     void
 */
void print_usage(const char* prog_name)
{
    printf("Usage: %s -user<name> -server<host_or_ip>\n", prog_name);
    printf("  -user<name>    Username (1 to %d characters)\n", MAX_USER_NAME - 1);
    printf("  -server<host>  Server hostname or IP address\n");
}

/*
- FUNCTION:    parse_args
- DESCRIPTION: Grabs the -user and -server flags off the command line so we know who we are and where we're connecting.
- PARAMETERS:  int argc - number of command line args passed in
-              char* argv[] - the actual command line strings
-              char* user_name - buffer to dump the parsed username into
-              char* server_host - buffer to dump the server host or IP into
- RETURNS:     int - 1 if everything parsed fine, 0 if something was missing or invalid
 */
int parse_args(int argc, char* argv[], char* user_name, char* server_host)
{
    int i;

    // start with clean empty strings so we know if a flag never showed up
    user_name[0] = '\0';
    server_host[0] = '\0';

    for (i = 1; i < argc; i++)
    {
        if (strncmp(argv[i], "-user", 5) == 0)
        {
            // handle both -userErik and -user Erik just in case
            // keeping MAX_USER_NAME - 1 here so we don't step past the buffer
            if (argv[i][5] != '\0')
            {
                strncpy(user_name, &argv[i][5], MAX_USER_NAME - 1);
                user_name[MAX_USER_NAME - 1] = '\0';
            }
            else if (i + 1 < argc)
            {
                i++;
                strncpy(user_name, argv[i], MAX_USER_NAME - 1);
                user_name[MAX_USER_NAME - 1] = '\0';
            }
            else
            {
                printf("Error: missing value after -user\n");
                return 0;
            }
        }
        else if (strncmp(argv[i], "-server", 7) == 0)
        {
            // same deal here, support -serverHost or -server Host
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

    // bail if either one is still empty
    if (user_name[0] == '\0' || server_host[0] == '\0')
    {
        printf("Error: both -user and -server are required.\n");
        return 0;
    }

    return 1;
}

/*
- FUNCTION:    connect_to_server
- DESCRIPTION: Resolves the server hostname, opens a TCP socket, and hooks us up to the server.
- PARAMETERS:  ClientState* state - pointer to our client state struct holding host, port, and socket info
- RETURNS:     int - 1 if we connected, 0 if DNS, socket, or connect bailed out
 */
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

    // look up the hostname or IP first
    server_info = gethostbyname(state->serverHost);
    if (server_info == NULL)
    {
        printf("Error: could not resolve server '%s'\n", state->serverHost);
        return 0;
    }

    // spin up the TCP socket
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

    // try to actually connect to the server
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


/*
- FUNCTION:    get_client_ip
- DESCRIPTION: finds and stores the client IP.
- PARAMETERS:  int socket_fd - socket info to check
                char* client_ip - theptr to store the ip addr in
- RETURNS:     int - 0 for error
 */
static int get_client_ip(int socket_fd, char* client_ip)
{
    struct sockaddr_in local_address;
    socklen_t address_length = sizeof(local_address);

    if (getsockname(socket_fd, (struct sockaddr*)&local_address, &address_length) < 0)
    {
        return 0;
    }

    return inet_ntop(AF_INET, &local_address.sin_addr, client_ip, IP_ADDRESS_LENGTH) != NULL;
}

/*
- FUNCTION:     send_packet
- DESCRIPTION:  sends a packet of data to the socket.
- PARAMETERS:   int socket_fd - socket info 
                const void* data - the data to send
                size_t data_length - the length of the data to send
- RETURNS:      int - 0 for error 1 for successful send
 */
static int send_packet(int socket_fd, const void* data, size_t data_length)
{
    const char* bytes = data;
    size_t bytes_sent = 0;

    while (bytes_sent < data_length)
    {
        ssize_t result = send(socket_fd, bytes + bytes_sent, data_length - bytes_sent, MSG_NOSIGNAL);
        if (result < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }
            return 0;
        }

        if (result == 0)
        {
            return 0;
        }

        bytes_sent += (size_t)result;
    }

    return 1;
}

/*
- FUNCTION:     recv_packet
- DESCRIPTION:  function for receiving a packet of data from the socket.
- PARAMETERS:   int socket_fd - socket info 
                void* buffer - buffer to store the data
                size_t data_length - the length of the data to send
- RETURNS:      int - 0 for error 1 for successful send
 */
static int recv_packet(int socket_fd, void* buffer, size_t data_length)
{
    char* bytes = (char*)buffer;
    size_t bytes_read = 0;

    // loop until we've read the entire Envelope struct off the stream
    while (bytes_read < data_length)
    {
        ssize_t result = recv(socket_fd, bytes + bytes_read, data_length - bytes_read, 0);
        if (result < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }
            return 0;
        }

        if (result == 0)
        {
            return 0;
        }

        bytes_read += (size_t)result;
    }

    return 1;
}


/*
- FUNCTION:     render_pretty_message
- DESCRIPTION:  function to render a received message to the UI.
- PARAMETERS:   ClientState state - state of the client at the time 
                const PrettyMessage* pretty - ptr to the pretty message struct with the information to display
- RETURNS:      nothing
 */
static void render_pretty_message(ClientState* state, const PrettyMessage* pretty)
{
    char formatted_line[UI_CHAT_BUFFER];
    int should_blank = 0;

    if (state == NULL || pretty == NULL || state->msgWin == NULL)
    {
        return;
    }

    // lock the UI so incoming broadcasts and local typing don't clash in ncurses
    pthread_mutex_lock(&state->uiLock);

    if (state->nextOutputRow >= MAX_OUTPUT_LINES_DISPLAYED)
    {
        state->nextOutputRow = 0;
        should_blank = 1;
    }

    snprintf(formatted_line, sizeof(formatted_line), "%15.15s [%-5.5s] %-2.2s %-40.40s (%-8.8s)",
        pretty->displayIP,
        pretty->displayName,
        pretty->direction,
        pretty->messageLine1,
        pretty->receiptTime);

    display_win(state->msgWin, formatted_line, state->nextOutputRow, should_blank);
    state->nextOutputRow++;

    if (pretty->messageLine2[0] != '\0')
    {
        should_blank = 0;
        if (state->nextOutputRow >= MAX_OUTPUT_LINES_DISPLAYED)
        {
            state->nextOutputRow = 0;
            should_blank = 1;
        }

        snprintf(formatted_line, sizeof(formatted_line), "%15.15s [%-5.5s] %-2.2s %-40.40s (%-8.8s)",
            pretty->displayIP,
            pretty->displayName,
            pretty->direction,
            pretty->messageLine2,
            pretty->receiptTime);

        display_win(state->msgWin, formatted_line, state->nextOutputRow, should_blank);
        state->nextOutputRow++;
    }

    // put the cursor back in the input box so typing isn't interrupted
    if (state->chatWin != NULL)
    {
        wrefresh(state->chatWin);
    }

    pthread_mutex_unlock(&state->uiLock);
}

/*
- FUNCTION:     teardown_client
- DESCRIPTION:  function for shutting down the client.
- PARAMETERS:   ClientState state - state of the client at the time 
                WINDOW* chat_window - the chat window to destroy
                WINDOW* msgbox_window - the msgbox window to destroy
                int* curses_active - ptr to the number of active curses windows
- RETURNS:      nothing
 */
static void teardown_client(ClientState* state, WINDOW* chat_window, WINDOW* msgbox_window, int* curses_active)
{
    if (state == NULL)
    {
        return;
    }

    // flip the flag and shut down the read side so recv_packet() wakes up if blocked
    state->isConnected = false;
    if (state->socketID >= 0)
    {
        shutdown(state->socketID, SHUT_RDWR);
    }

    pthread_join(state->recvThreadID, NULL);

    if (curses_active != NULL && *curses_active)
    {
        if (chat_window != NULL)
        {
            destroy_win(chat_window);
        }
        if (msgbox_window != NULL)
        {
            destroy_win(msgbox_window);
        }
        endwin();
        *curses_active = 0;
    }

    pthread_mutex_destroy(&state->uiLock);
    disconnect_from_server(state);
}

/*
- FUNCTION:    send_chat_message
- DESCRIPTION: Chops a raw chat message into Envelopes and sends them over the socket.
- PARAMETERS:  ClientState* state - pointer to our active client state
-              const char* local_ip - our local IP string (falls back to 127.0.0.1 if empty)
-              const char* msg_text - the actual text we want to send
- RETURNS:     int - 1 if all chunks went out fine, 0 if something went wrong
 */
int send_chat_message(ClientState* state, const char* local_ip, const char* msg_text)
{
    Envelope envelopes[MAX_ENVELOPE_CHUNKS];
    char sender_ip[IP_ADDRESS_LENGTH];
    char sender_name[MAX_USER_NAME];
    char raw_copy[MAX_MSG_INPUT];
    int chunk_count;
    int i;

    if (state == NULL || !state->isConnected || state->socketID < 0 || msg_text == NULL)
    {
        return 0;
    }

    memset(sender_ip, 0, sizeof(sender_ip));
    memset(sender_name, 0, sizeof(sender_name));
    memset(raw_copy, 0, sizeof(raw_copy));

    if (local_ip != NULL && local_ip[0] != '\0')
    {
        strncpy(sender_ip, local_ip, IP_ADDRESS_LENGTH - 1);
        sender_ip[IP_ADDRESS_LENGTH - 1] = '\0';
    }
    else
    {
        strncpy(sender_ip, "127.0.0.1", IP_ADDRESS_LENGTH - 1);
        sender_ip[IP_ADDRESS_LENGTH - 1] = '\0';
    }

    strncpy(sender_name, state->userID, MAX_USER_NAME - 1);
    sender_name[MAX_USER_NAME - 1] = '\0';

    strncpy(raw_copy, msg_text, MAX_FULL_MESSAGE_LENGTH);
    raw_copy[MAX_FULL_MESSAGE_LENGTH] = '\0';

    chunk_count = splitMessageIntoEnvelopes(envelopes, sender_ip, sender_name, raw_copy);
    if (chunk_count <= 0)
    {
        return 0;
    }

    for (i = 0; i < chunk_count; i++)
    {
        if (!send_packet(state->socketID, &envelopes[i], sizeof(Envelope)))
        {
            perror("Error sending envelope");
            return 0;
        }
    }

    return 1;
}

/*
- FUNCTION:    receive_thread_func
- DESCRIPTION: Background pthread loop that listens for incoming Envelopes, formats them, and hands them to the UI.
- PARAMETERS:  void* arg - void pointer to our ClientState struct
- RETURNS:     void* - always returns NULL when the connection drops or closes
 */
void* receive_thread_func(void* arg)
{
    ClientState* state = (ClientState*)arg;
    Envelope incoming;
    Envelope chunk_buf[MAX_ENVELOPE_CHUNKS];
    int collected_chunks = 0;
    int expected_msg_id = -1;
    char full_msg[MAX_MSG_INPUT];
    char time_buf[TIMESTAMP_LENGTH];
    time_t now;
    struct tm* tm_now;
    PrettyMessage pretty;

    if (state == NULL)
    {
        return NULL;
    }

    memset(chunk_buf, 0, sizeof(chunk_buf));

    while (state->isConnected && state->socketID >= 0)
    {
        if (!recv_packet(state->socketID, &incoming, sizeof(Envelope)))
        {
            state->isConnected = false;
            break;
        }

        // wait for all chunks of a multi-part message before reassembling and displaying
        if (incoming.chunkCount <= 1)
        {
            collected_chunks = 0;
            expected_msg_id = -1;
        }
        else
        {
            if (incoming.messageId != expected_msg_id || collected_chunks >= MAX_ENVELOPE_CHUNKS)
            {
                collected_chunks = 0;
                expected_msg_id = incoming.messageId;
            }

            chunk_buf[collected_chunks] = incoming;
            collected_chunks++;

            if (collected_chunks < incoming.chunkCount)
            {
                continue;
            }

            if (reassembleEnvelopeChunks(chunk_buf, collected_chunks, full_msg, sizeof(full_msg)) > 0)
            {
                strncpy(incoming.rawMessage, full_msg, MAX_MSG_INPUT - 1);
                incoming.rawMessage[MAX_MSG_INPUT - 1] = '\0';
            }

            collected_chunks = 0;
            expected_msg_id = -1;
        }

        now = time(NULL);
        tm_now = localtime(&now);
        if (tm_now != NULL)
        {
            strftime(time_buf, sizeof(time_buf), "%H:%M:%S", tm_now);
        }
        else
        {
            strncpy(time_buf, "00:00:00", sizeof(time_buf) - 1);
            time_buf[sizeof(time_buf) - 1] = '\0';
        }

        pretty = buildPrettyMessage(&incoming, time_buf, state->clientIP, state->userID);
        render_pretty_message(state, &pretty);
    }

    return NULL;
}

/*
- FUNCTION:    disconnect_from_server
- DESCRIPTION: Marks us disconnected and closes the socket cleanly.
- PARAMETERS:  ClientState* state - pointer to our client state struct
- RETURNS:     void
 */
void disconnect_from_server(ClientState* state)
{
    if (state == NULL)
    {
        return;
    }

    state->isConnected = false;

    if (state->socketID >= 0)
    {
        close(state->socketID);
        state->socketID = -1;
    }
}

/*
- FUNCTION:    main
- DESCRIPTION: Entry point for the chat client. Parses CLI flags, connects to the server, and cleans up on exit.
- PARAMETERS:  int argc - number of command line args
-              char* argv[] - command line argument array
- RETURNS:     int - 0 on normal exit, 1 if args or connection failed
 */
int main(int argc, char* argv[])
{
    ClientState client;
    char client_ip[IP_ADDRESS_LENGTH];
    int curses_active = 0;
    int send_failed = 0;
    int saved_errno = 0;

    // zero everything out and set defaults before we start
    memset(&client, 0, sizeof(client));
    client.serverPort = DEFAULT_PORT;
    client.socketID = -1;
    client.isConnected = false;

    //threading variables
    pthread_t threadId; 


    if (!parse_args(argc, argv, client.userID, client.serverHost))
    {
        print_usage(argv[0]);
        return 1;
    }

    if (!connect_to_server(&client))
    {
        return 1;
    }

    // grab our local IP so outgoing vs incoming messages get labeled properly
    if (!get_client_ip(client.socketID, client_ip))
    {
        perror("Error getting local client IP");
        close(client.socketID);
        return 1;
    }

    strncpy(client.clientIP, client_ip, IP_ADDRESS_LENGTH - 1);
    client.clientIP[IP_ADDRESS_LENGTH - 1] = '\0';

    // initialize ncurses windows and UI mutex before starting the receive thread
    WINDOW* chat_window, * msgbox_window;

    initscr();
    cbreak();
    noecho();
    refresh();
    curses_active = 1;

    // output area
    int msg_startx = 1;
    int msg_width = MAX_OUTPUT_CHARS_DISPLAYED + 2; // room for 78 chars plus 2 border columns
    int msg_starty = 0;
    int msg_height = MAX_OUTPUT_LINES_DISPLAYED + 2; // 10 lines plus 2 border rows

    // input area
    int chat_startx = 1;
    int chat_width = MAX_OUTPUT_CHARS_DISPLAYED + 4; // room for 80 chars plus 2 border columns
    int chat_starty = msg_height;
    int chat_height = LINES - chat_starty;

    char char_buf[UI_CHAT_BUFFER];

    msgbox_window = create_newwin(msg_height, msg_width, msg_starty, msg_startx);
    scrollok(msgbox_window, TRUE);
    chat_window = create_newwin(chat_height, chat_width, chat_starty, chat_startx);
    scrollok(chat_window, TRUE);

    client.msgWin = msgbox_window;
    client.chatWin = chat_window;
    client.nextOutputRow = 0;
    pthread_mutex_init(&client.uiLock, NULL);

    if (pthread_create(&client.recvThreadID, NULL, receive_thread_func, &client) != 0)
    {
        perror("Error creating receive thread");
        client.isConnected = false;
        destroy_win(chat_window);
        destroy_win(msgbox_window);
        endwin();
        pthread_mutex_destroy(&client.uiLock);
        disconnect_from_server(&client);
        return 1;
    }

    // main chat loop: send messages until the user types ">>bye<<" or the connection drops
    while (client.isConnected)
    {
        input_window(chat_window, char_buf);

        if (!client.isConnected)
        {
            break;
        }

        if (strcmp(char_buf, ">>bye<<") == 0)
        {
            // let the server know we're heading out before closing down
            send_chat_message(&client, client_ip, char_buf);
            break;
        }

        if (char_buf[0] != '\0' && !send_chat_message(&client, client_ip, char_buf))
        {
            saved_errno = errno;
            send_failed = 1;
            break;
        }
    }

    teardown_client(&client, chat_window, msgbox_window, &curses_active);

    if (send_failed)
    {
        errno = saved_errno;
        perror("Error sending message");
        return 1;
    }

    return 0;
}