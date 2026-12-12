#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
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
int send_chat_message(ClientState* state, const char* local_ip, const char* msg_text)
{
    Envelope envelopes[MAX_ENVELOPE_CHUNKS];
    char sender_ip[IP_ADDRESS_LENGTH];
    char sender_name[MAX_USER_NAME];
    char receiver_ip[IP_ADDRESS_LENGTH];
    char raw_copy[MAX_MSG_INPUT];
    int chunk_count;
    int i;

    if (state == NULL || !state->isConnected || state->socketID < 0 || msg_text == NULL)
    {
        return 0;
    }

    memset(sender_ip, 0, sizeof(sender_ip));
    memset(sender_name, 0, sizeof(sender_name));
    memset(receiver_ip, 0, sizeof(receiver_ip));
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

    strncpy(receiver_ip, state->serverHost, IP_ADDRESS_LENGTH - 1);
    receiver_ip[IP_ADDRESS_LENGTH - 1] = '\0';

    strncpy(raw_copy, msg_text, MAX_FULL_MESSAGE_LENGTH);
    raw_copy[MAX_FULL_MESSAGE_LENGTH] = '\0';

    chunk_count = splitMessageIntoEnvelopes(envelopes, sender_ip, sender_name, receiver_ip, raw_copy);
    if (chunk_count <= 0)
    {
        return 0;
    }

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

    while (state->isConnected && state->socketID >= 0)
    {
        ssize_t bytes_read = recv(state->socketID, &incoming, sizeof(Envelope), 0);
        if (bytes_read <= 0)
        {
            state->isConnected = false;
            break;
        }

        if (reassembleEnvelopeChunks(&incoming, 1, full_msg, sizeof(full_msg)) > 0)
        {
            strncpy(incoming.rawMessage, full_msg, MAX_MSG_INPUT - 1);
            incoming.rawMessage[MAX_MSG_INPUT - 1] = '\0';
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

        pretty = buildPrettyMessage(&incoming, time_buf, "127.0.0.1", state->userID);
        displayMessage(&pretty);
    }

    return NULL;
}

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

int main(int argc, char* argv[])
{
    ClientState client;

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

    close(client.socketID);
    client.isConnected = false;
    return 0;
}