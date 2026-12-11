#include <stdio.h>
#include <string.h>
#include "../inc/chatClient.h"

void print_usage(const char* prog_name)
{
    printf("Usage: %s -user<name> -server<host_or_ip>\n", prog_name);
    printf("  -user<name>    Username (1 to %d characters)\n", MAX_USER_NAME-1);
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
                strncpy(server_host, &argv[i][7], 127);
                server_host[127] = '\0';
            }
            else if (i + 1 < argc)
            {
                i++;
                strncpy(server_host, argv[i], 127);
                server_host[127] = '\0';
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

int main(int argc, char* argv[])
{
    char user_name[MAX_USER_NAME + 1];
    char server_host[128];

    if (!parse_args(argc, argv, user_name, server_host))
    {
        print_usage(argv[0]);
        return 1;
    }

    printf("Parsed OK -> user: '%s', server: '%s'\n", user_name, server_host);
    return 0;
}