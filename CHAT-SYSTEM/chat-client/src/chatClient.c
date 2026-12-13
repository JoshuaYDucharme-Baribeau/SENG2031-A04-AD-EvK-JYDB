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
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include "chatClient.h"

/*
- FUNCTION:    print_usage
- DESCRIPTION: Prints out how to actually run the client if someone messes up the flags.
- PARAMETERS:  const char* prog_name - whatever the executable was called as (argv[0])
- RETURNS:     void
 */
void print_usage(const char* prog_name)
{
    printf("Usage: %s -user<name> -server<host_or_ip>\n", prog_name);
    printf("  -user<name>    Username (1 to %d characters)\n", MAX_USER_NAME);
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
- FUNCTION:    send_chat_message
- DESCRIPTION: Chops a raw chat message into Envelopes and blasts them over the socket to the server.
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
    char receiver_ip[IP_ADDRESS_LENGTH];
    char raw_copy[MAX_MSG_INPUT];
    int chunk_count;
    int i;

    // make sure we're actually connected and have something to send
    if (state == NULL || !state->isConnected || state->socketID < 0 || msg_text == NULL)
    {
        return 0;
    }

    memset(sender_ip, 0, sizeof(sender_ip));
    memset(sender_name, 0, sizeof(sender_name));
    memset(receiver_ip, 0, sizeof(receiver_ip));
    memset(raw_copy, 0, sizeof(raw_copy));

    // use whatever local IP we got, or default to localhost if nothing was passed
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

    strncpy(receiver_ip, state->serverHost, IP_ADDRESS_LENGTH - 1);
    receiver_ip[IP_ADDRESS_LENGTH - 1] = '\0';

    strncpy(raw_copy, msg_text, MAX_FULL_MESSAGE_LENGTH);
    raw_copy[MAX_FULL_MESSAGE_LENGTH] = '\0';

    // pack the message into 40-char chunks using the common helper
    chunk_count = splitMessageIntoEnvelopes(envelopes, sender_ip, sender_name, receiver_ip, raw_copy);
    if (chunk_count <= 0)
    {
        return 0;
    }

    // ship each envelope struct one by one
    for (i = 0; i < chunk_count; i++)
    {
        ssize_t sent = send(state->socketID, &envelopes[i], sizeof(Envelope), 0);
        if (sent != (ssize_t)sizeof(Envelope))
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
    char full_msg[MAX_MSG_INPUT];
    char time_buf[TIMESTAMP_LENGTH];
    time_t now;
    struct tm* tm_now;
    PrettyMessage pretty;

    if (state == NULL)
    {
        return NULL;
    }

    // keep listening until we disconnect or the server boots us
    while (state->isConnected && state->socketID >= 0)
    {
        ssize_t bytes_read = recv(state->socketID, &incoming, sizeof(Envelope), 0);
        if (bytes_read <= 0)
        {
            state->isConnected = false;
            break;
        }

        // unpack the envelope text back into a clean string
        if (reassembleEnvelopeChunks(&incoming, 1, full_msg, sizeof(full_msg)) > 0)
        {
            strncpy(incoming.rawMessage, full_msg, MAX_MSG_INPUT - 1);
            incoming.rawMessage[MAX_MSG_INPUT - 1] = '\0';
        }

        // grab the current timestamp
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

        // format the PrettyMessage and hand it off to displayMessage
        pretty = buildPrettyMessage(&incoming, time_buf, "127.0.0.1", state->userID);
        displayMessage(&pretty);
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

    // zero everything out and set defaults before we start
    memset(&client, 0, sizeof(client));
    client.serverPort = DEFAULT_PORT;
    client.socketID = -1;
    client.isConnected = false;

    if (!parse_args(argc, argv, client.userID, client.serverHost))
    {
        print_usage(argv[0]);
        return 1;
    }

    if (!connect_to_server(&client))
    {
        return 1;
    }

    printf("Connected '%s' to %s:%d (socket %d)\n",
        client.userID, client.serverHost, client.serverPort, client.socketID);

    // quick cleanup for now until the full UI loop is wired in
    disconnect_from_server(&client);
    return 0;
}