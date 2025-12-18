#ifndef BACKEND_
#define BACKEND_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <jni.h>
#include <math.h>
#include <stdatomic.h>
#include <stdarg.h>  // for variadic functions

// Cross-platform socket and sleep
#ifdef _WIN32
    #define _WINSOCK_DEPRECATED_NO_WARNINGS
    #include <winsock2.h>
    #include <windows.h>  // For Sleep()
    typedef int socklen_t;   // <-- add this line
#else
    #include <unistd.h>    // For usleep()
    #include <arpa/inet.h> // For sockaddr_in, inet_addr
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <netdb.h>
    typedef int SOCKET;    // On Linux, socket descriptors are ints
    #define INVALID_SOCKET (-1)
    #define SOCKET_ERROR   (-1)
    #define closesocket(s) close(s)
    #define Sleep(ms) usleep((ms) * 1000)  // Sleep expects milliseconds on Windows
    typedef void* LPVOID;
    typedef void* DWORD;
    #ifndef WINAPI
        #define WINAPI
    #endif
    extern bool unix_sock;
    #include <sys/un.h>
#endif

// Global variables
static const char *host = "127.0.0.1";
extern JavaVM *jvm;

// Function prototype
void send_fmt(SOCKET s, const char *fmt, ...);
SOCKET connect_with_retry(const char *host, int port, const char *name, const char *unix_path);

#endif // BACKEND_
