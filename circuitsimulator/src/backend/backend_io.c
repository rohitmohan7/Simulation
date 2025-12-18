#include "backend.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>

#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #include <windows.h>
#else
  /* POSIX / Linux compatibility for Windows socket types/functions used in the code */
  #include <sys/types.h>
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  #include <netdb.h>
  #include <fcntl.h>

  typedef int SOCKET;
  #define INVALID_SOCKET (-1)
  #define SOCKET_ERROR   (-1)
  //#define closesocket close

  /* Provide simple mappings for WinSock helpers used in the code */
  static inline int WSAGetLastError(void) { return errno; }
  static inline void WSACleanup(void) { /* no-op on POSIX */ }
  /* WSAStartup is sometimes called elsewhere; provide a no-op stub here if needed */
  #define WSAStartup(a,b) (0)

#endif

#define MAX_TOKENS 16

// Split one command line into tokens. Supports quoted tokens with double quotes.
// Returns number of tokens, tokens[] are allocated pointers (must free each) and caller frees them.
static int parse_tokens(const char *line, char *tokens[], int max_tokens) {
    int count = 0;
    const char *p = line;

    while (*p && count < max_tokens) {
        // Skip leading spaces/tabs
        while (*p == ' ' || *p == '\t') p++;
        if (!*p || *p == '\r' || *p == '\n') break;

        if (*p == '"') {
            // Quoted token
            p++; // skip opening quote
            const char *start = p;
            // find closing quote
            while (*p && *p != '"') p++;
            size_t len = (size_t)(p - start);
            char *tok = (char *)malloc(len + 1);
            if (!tok) break;
            memcpy(tok, start, len);
            tok[len] = '\0';
            tokens[count++] = tok;
            if (*p == '"') p++; // skip closing quote
        } else {
            // Unquoted token
            const char *start = p;
            while (*p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n') p++;
            size_t len = (size_t)(p - start);
            char *tok = (char *)malloc(len + 1);
            if (!tok) break;
            memcpy(tok, start, len);
            tok[len] = '\0';
            tokens[count++] = tok;
        }
    }

    return count;
}

static void free_tokens(char *tokens[], int n) {
    for (int i = 0; i < n; ++i) {
        free(tokens[i]);
        tokens[i] = NULL;
    }
}

// Helper: send a null-terminated message to client (with \n)
void send_fmt(SOCKET s, const char *fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    // ensure newline
    size_t len = strlen(buf);
    if (len == 0 || buf[len-1] != '\n') {
        if (len + 1 < sizeof(buf)) {
            buf[len] = '\n';
            buf[len+1] = '#';
            buf[len+2] = ' ';
            buf[len+3] = '\0';
        }
    }
    send(s, buf, (int)strlen(buf), 0);
}
void spi_backend_io(SOCKET client, char *tokens[], int argc);
void i2c_backend_io(SOCKET client, char *tokens[], int argc);
// Handle a single parsed command (tokens array, argc)
// Recognizes: spi dump <int> <int> <filepath>
static void handle_command(SOCKET client, char *tokens[], int argc) {
    if (argc == 0) {
        send_fmt(client, "ERR empty command");
        return;
    }

    if (strcmp(tokens[0], "spi") == 0) {
        return spi_backend_io(client, tokens, argc);
    }
    else if (strcmp(tokens[0], "i2c") == 0)
    {
        return i2c_backend_io(client, tokens, argc);
    } else if (strcmp(tokens[0], "exit") == 0) {
        send_fmt(client, "Exiting!");
        exit(0);
    }

    // Unknown command
    send_fmt(client, "ERR unknown command");
}

#define BACKEND_IO_UNIX_PATH "/tmp/backendio"

DWORD WINAPI io_loop(LPVOID param)
{
    SOCKET server_sock, client_sock;

#ifdef _WIN32
    struct sockaddr_in server, client;

    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock == INVALID_SOCKET) {
        printf("IO Socket creation failed. Error Code: %d\n", WSAGetLastError());
        exit(1);
    }

    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_family = AF_INET;
    server.sin_port = htons(4000);

    if (bind(server_sock, (struct sockaddr *)&server, sizeof(server)) == SOCKET_ERROR) {
        printf("Bind failed. Error Code: %d\n", WSAGetLastError());
        closesocket(server_sock);
        WSACleanup();
        exit(1);
    }

    if (listen(server_sock, SOMAXCONN) == SOCKET_ERROR) {
        printf("Listen failed. Error Code: %d\n", WSAGetLastError());
        closesocket(server_sock);
        WSACleanup();
        exit(1);
    }

    printf("Server listening on port 4000...\n");

    int c = sizeof(struct sockaddr_in);
#else
    int sock_domain = AF_INET;
    if (unix_sock) sock_domain = AF_UNIX;

    server_sock = socket(sock_domain, SOCK_STREAM, 0);
    if (server_sock == INVALID_SOCKET) {
        perror("Socket creation failed");
        exit(1);
    }

    struct sockaddr_storage server;
    socklen_t server_len;

    if (unix_sock) {
        struct sockaddr_un addr;
        memset(&addr, 0, sizeof(addr));
        addr.sun_family = AF_UNIX;
        // fixed path for backend I/O server
        snprintf(addr.sun_path, sizeof(addr.sun_path), "%s", BACKEND_IO_UNIX_PATH);
        // remove any stale socket file
        unlink(addr.sun_path);

        memcpy(&server, &addr, sizeof(addr));
        server_len = sizeof(addr);
    } else {
        struct sockaddr_in addr;
        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_port = htons(4000);
        addr.sin_addr.s_addr = INADDR_ANY;

        memcpy(&server, &addr, sizeof(addr));
        server_len = sizeof(addr);
    }

    if (bind(server_sock, (struct sockaddr *)&server, server_len) == SOCKET_ERROR) {
        perror("Bind failed");
        closesocket(server_sock);
        exit(1);
    }

    if (listen(server_sock, SOMAXCONN) == SOCKET_ERROR) {
        perror("Listen failed");
        closesocket(server_sock);
        exit(1);
    }

    if (unix_sock) {
        printf("Server listening on UNIX %s...\n", BACKEND_IO_UNIX_PATH);
    } else {
        printf("Server listening on port 4000...\n");
    }

    struct sockaddr_storage client;
    socklen_t c = unix_sock ? (socklen_t)sizeof(struct sockaddr_un)
                            : (socklen_t)sizeof(struct sockaddr_in);
#endif

    char recvbuf[256] = {0};
    int recvlen;

    // 6. Main loop: accept clients forever
    while (1) {
#ifdef _WIN32
        client_sock = accept(server_sock, (struct sockaddr *)&client, &c);
#else
        client_sock = accept(server_sock, (struct sockaddr *)&client, &c);
#endif
        if (client_sock == INVALID_SOCKET) {
#ifdef _WIN32
            printf("Accept failed. Error Code: %d\n", WSAGetLastError());
#else
            perror("Accept failed");
#endif
            exit(1);  // break only on fatal errors
        }

#ifdef _WIN32
        printf("Connection accepted from %s:%d\n",
               inet_ntoa(client.sin_addr), ntohs(client.sin_port));
#else
        if (!unix_sock) {
            struct sockaddr_in *cin = (struct sockaddr_in *)&client;
            printf("Connection accepted from %s:%d\n",
                   inet_ntoa(cin->sin_addr), ntohs(cin->sin_port));
        } else {
            // For AF_UNIX, the peer path is usually abstract/empty; log the server path.
            printf("Connection accepted on UNIX %s\n", BACKEND_IO_UNIX_PATH);
        }
#endif

        send_fmt(client_sock, "Welcome to server. Send commands terminated by newline.");

        // Per-connection: incremental receive and process newline-separated commands.
        char *acc = (char *)malloc(1);
        size_t acc_len = 0;
        if (!acc) {
            closesocket(client_sock);
            continue;
        }
        acc[0] = '\0';

        // Handle this client until disconnect
        while ((recvlen = recv(client_sock, recvbuf, sizeof(recvbuf) - 1, 0)) > 0) {
            recvbuf[recvlen] = '\0';

            char *newacc = (char *)realloc(acc, acc_len + (size_t)recvlen + 1);
            if (!newacc) {
                free(acc);
                send_fmt(client_sock, "ERR server out of memory");
                break;
            }
            acc = newacc;
            memcpy(acc + acc_len, recvbuf, recvlen + 1);
            acc_len += (size_t)recvlen;

            char *line_start = acc;
            char *newline;
            while ((newline = strchr(line_start, '\n')) != NULL) {
                char *end = newline;
                if (end > line_start && *(end - 1) == '\r') end--;

                size_t linelen = (size_t)(end - line_start);
                char *line = (char *)malloc(linelen + 1);
                if (!line) {
                    send_fmt(client_sock, "ERR server out of memory");
                    line_start = newline + 1;
                    continue;
                }
                memcpy(line, line_start, linelen);
                line[linelen] = '\0';

                char *tokens[MAX_TOKENS];
                int argc = parse_tokens(line, tokens, MAX_TOKENS);

                if (argc > 0) {
                    printf("CMD: \"%s\"\n", line);
                    handle_command(client_sock, tokens, argc);
                }

                free_tokens(tokens, argc);
                free(line);

                line_start = newline + 1;
            }

            size_t leftover = (size_t)(acc + acc_len - line_start);
            if (leftover > 0 && line_start != acc) {
                memmove(acc, line_start, leftover);
                acc[leftover] = '\0';
                acc_len = leftover;
                char *shrunk = (char*)realloc(acc, acc_len + 1);
                if (shrunk) acc = shrunk;
            } else if (line_start == acc) {
                // no complete line
            } else {
                free(acc);
                acc = (char*)malloc(1);
                acc[0] = '\0';
                acc_len = 0;
            }
        }

        if (recvlen == 0) {
            printf("Client disconnected.\n");
        } else if (recvlen == SOCKET_ERROR) {
#ifdef _WIN32
            printf("recv failed. Error Code: %d\n", WSAGetLastError());
#else
            perror("recv failed");
#endif
            exit(1);
        }

        closesocket(client_sock);
    }

    closesocket(server_sock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
