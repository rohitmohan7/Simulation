#include "backend.h"

JavaVM *jvm = NULL;

/* io_loop is defined in another C file (you said). Just declare appropriate signature. */
DWORD WINAPI io_loop(LPVOID param);
#ifdef _WIN32
//DWORD WINAPI io_loop(LPVOID param);
#else
#include <pthread.h>
bool unix_sock = true;
#endif

/* Only compile DllMain on Windows; Linux .so doesn't use DllMain */
#ifdef _WIN32
BOOL APIENTRY DllMain(HMODULE hModule,
                      DWORD  ul_reason_for_call,
                      LPVOID lpReserved) {
    switch (ul_reason_for_call) {
        case DLL_PROCESS_ATTACH:
            /*HANDLE monitor_thread = CreateThread(NULL, 0, i2cloop, NULL, 0, NULL);
            if (monitor_thread == NULL) {
                printf("Failed to create main thread loop: %d\n", GetLastError());
            }*/

            HANDLE adc_thread = CreateThread(NULL, 0, io_loop, NULL, 0, NULL);
            if (adc_thread == NULL)
            {
                printf("Failed to create io loop thread. Error Code: %d\n", GetLastError());
                Sleep(50);
                exit(1);
            }

            printf("Backend Loaded!\n");
            break;

        case DLL_THREAD_ATTACH:
        case DLL_THREAD_DETACH:
        case DLL_PROCESS_DETACH:
            break;
    }
    return TRUE;
}
#else
#ifndef IS_PROC
__attribute__((constructor))
static void backend_init(void) {
    pthread_t thread;
    if (pthread_create(&thread, NULL, io_loop, NULL) != 0) {
        perror("Failed to create io loop thread");
        exit(1);
    }
    printf("Backend Loaded!\n");
}
#endif
#endif /* _WIN32 */

SOCKET connect_with_retry(const char *host, int port, const char *name, const char *unix_path)
{
    SOCKET sock;

    int sock_type = AF_INET;
#ifndef _WIN32
    if (unix_sock)
    {
        sock_type = AF_UNIX;
    }
#endif

    sock = socket(sock_type, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET)
    {
#ifdef _WIN32
        printf("[%s] Socket creation failed. Error Code: %d\n", name, WSAGetLastError());
#else
        perror("Socket creation failed");
#endif
        exit(1);
    }

    struct sockaddr_storage server; // large enough for either AF_INET or AF_UNIX
    socklen_t server_len;

#ifndef _WIN32
    if (unix_sock)
    {
        struct sockaddr_un *addr = (struct sockaddr_un *)&server;
        memset(addr, 0, sizeof(*addr));
        addr->sun_family = AF_UNIX;
        port -= 1; // minus 1 from port
        snprintf(addr->sun_path, sizeof(addr->sun_path), "%s%d", unix_path, port);
        server_len = sizeof(*addr);

        printf("[%s] Connecting to unix socket %s...\n", name, addr->sun_path);
    }
    else
#endif
    {
        struct sockaddr_in *addr = (struct sockaddr_in *)&server;
        memset(addr, 0, sizeof(*addr));
        addr->sin_family = AF_INET;
        addr->sin_port = htons(port);
        addr->sin_addr.s_addr = inet_addr(host);
        server_len = sizeof(*addr);

        printf("[%s] Connecting to %s:%d...\n", name, host, port);
    }

    while (connect(sock, (struct sockaddr *)&server, server_len) == SOCKET_ERROR)
    {
#ifdef _WIN32
        Sleep(1000);
#else
        sleep(1);
#endif
    }

    printf("[%s] Connected successfully!\n", name);
    return sock;
}


//TBD Move stuff from below
#define ADC_NUM 2
static _Atomic jobject adc_jinst[ADC_NUM];
static _Atomic int adc_port[ADC_NUM] = {0, 0};
static _Atomic SOCKET adc_sock[ADC_NUM] = { SOCKET_ERROR, SOCKET_ERROR };

enum
{
    ADC_1_CONVERT,
    ADC_2_CONVERT,
    ADC_RESOLUTION
};


void callAdcConvert1Callback(int port_index, jint channel)
{
    if (port_index < 0 || port_index >= ADC_NUM)
    {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (adc_jinst[port_index] == NULL)
    {
        printf("callOutCallback ignored ADC port %d pin not registered! check if pin exists in circuit!\n", port_index);
        exit(1); // should we exit ?
    }

    JNIEnv *env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);

    jclass cls = (*env)->GetObjectClass(env, adc_jinst[port_index]);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "startConvert1", "(I)V");
    if (!callbackMethod)
    {
        printf("Failed to find startConvert1 method in Java object\n");
        Sleep(50);
        exit(1);
    }

    (*env)->CallVoidMethod(env, adc_jinst[port_index], callbackMethod, channel);
}

void callAdcConvert2Callback(int port_index, jint channel)
{
    if (port_index < 0 || port_index >= ADC_NUM)
    {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (adc_jinst[port_index] == NULL)
    {
        printf("callOutCallback ignored ADC port %d pin not registered! check if pin exists in circuit!\n", port_index);
        exit(1); // should we exit ?
    }

    JNIEnv *env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);

    jclass cls = (*env)->GetObjectClass(env, adc_jinst[port_index]);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "startConvert2", "(I)V");
    if (!callbackMethod)
    {
        printf("Failed to find startConvert2 method in Java object\n");
        Sleep(50);
        exit(1);
    }

    (*env)->CallVoidMethod(env, adc_jinst[port_index], callbackMethod, channel);
}

void callAdcResolutionCallback(int port_index, jint resolution)
{
    if (port_index < 0 || port_index >= ADC_NUM)
    {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (adc_jinst[port_index] == NULL)
    {
        printf("callOutCallback ignored ADC port %d pin not registered! check if pin exists in circuit!\n", port_index);
        exit(1); // should we exit ?
    }

    JNIEnv *env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);

    jclass cls = (*env)->GetObjectClass(env, adc_jinst[port_index]);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "setResolution", "(I)V");
    if (!callbackMethod)
    {
        printf("Failed to find setResolution method in Java object\n");
        Sleep(50);
        exit(1);
    }

    (*env)->CallVoidMethod(env, adc_jinst[port_index], callbackMethod, resolution);
}

/* ADC loop signature: use Windows type on Windows; pthread type on Linux */
#ifdef _WIN32
DWORD WINAPI adc_loop(LPVOID param)
#else
void* adc_loop(void* param)
#endif
{
    int port_index = *((int *)param);
#ifndef _WIN32
    /* free heap arg if caller allocated it (createAdcThread below does) */
    free(param);
#endif

    int port = adc_port[port_index];
    SOCKET sock;
    struct sockaddr_in server;

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET)
    {
#ifdef _WIN32
        printf("[%d] Socket creation failed. Error Code: %d\n", port, WSAGetLastError());
#else
        perror("Socket creation failed");
#endif
        exit(1);
    }

    server.sin_addr.s_addr = inet_addr(host);
    server.sin_family = AF_INET;
    server.sin_port = htons(port);

    printf("ADC Connect %d...\n", port);

    while (connect(sock, (struct sockaddr *)&server, sizeof(server)) == SOCKET_ERROR)
    {
        // printf("[%s] Waiting for server...\n", name);
        Sleep(1000); // Wait 1 second before retry
    }

    adc_sock[port_index] = sock; // TBD check if write is necessary ?
    printf("[%d] Connected successfully!\n", port);
    unsigned char buffer[10];
    // run ADC loop !
    while (true)
    {
        int bytes = recv(sock, (char*)buffer, 1, 0);

        if (bytes == 1) {
            uint8_t val = buffer[0];
            uint8_t cmd = val & 0x07;

            switch(cmd) {
                case ADC_1_CONVERT:
                {
                    uint8_t channel = (val >> 3) & 0x1F;
                    callAdcConvert1Callback(port_index, channel);
                    break;
                }
                case ADC_2_CONVERT:
                {
                    uint8_t channel = (val >> 3) & 0x1F;
                    callAdcConvert2Callback(port_index, channel);
                    break;
                }
                case ADC_RESOLUTION:
                {
                    uint8_t resolution = (val >> 3) & 0x1F;
                    callAdcResolutionCallback(port_index, resolution);
                    break;
                }
                default:
                    break;
            }

        } else {
            printf("[ADC: %d] error recieved %d bytes!\n", port_index, bytes);
            exit(1);
        }

    }

#ifdef _WIN32
    return 0;
#else
    return NULL;
#endif
}


void sendAdcConvert(int port_index, uint16_t val, bool convert1)
{
    if (adc_sock[port_index] == SOCKET_ERROR)
    {
        printf("Ignoring GPIO send sock is not connected!\n");
        return;
    }

    uint8_t byte_to_send = convert1 ? ADC_1_CONVERT : ADC_2_CONVERT; // any byte you want to send
    send(adc_sock[port_index], (const char *)&byte_to_send, 1, 0);

    // send value:
    send(adc_sock[port_index], (const char *)&val, sizeof(val), 0);
}

JNIEXPORT void JNICALL Java_K22ADC0Elm_sendAdcConvert1(JNIEnv *env, jobject obj, jint port_index, jint val)
{
    sendAdcConvert(port_index, val, true);
}

JNIEXPORT void JNICALL Java_K22ADC0Elm_sendAdcConvert2(JNIEnv *env, jobject obj, jint port_index, jint val)
{
    sendAdcConvert(port_index, val, false);
}

/*
JNIEXPORT void JNICALL Java_K22ADC0Elm_sendAdcConvert1(JNIEnv *env, jobject obj, jint port_index, jint val)
{
    sendAdcConvert(port_index, val, true);
}*/

int createAdcThread(int portIn)
{
    // TBD handle removal/delete of port?
    for (int i = 0; i < ADC_NUM; i++)
    {
        if (adc_port[i] == portIn)
        {
            printf("adc Port %d already created!\n", portIn);
            return i;
        }

        if (adc_port[i] == 0)
        {
            // init to nulls
            atomic_store(&adc_jinst[i], NULL);

            adc_port[i] = portIn;

#ifdef _WIN32
            HANDLE adc_thread = CreateThread(NULL, 0, adc_loop, &i, 0, NULL);
            if (adc_thread == NULL)
            {
                printf("Failed to create adc thread. Error Code: %d\n", GetLastError());
                Sleep(50);
                exit(1);
            }
            printf("Created adc thread for port: %d!\n", portIn);
#else
            /* On Linux use pthread_create. avoid passing &i (stack addr) — allocate arg on heap */
            int *arg = malloc(sizeof(int));
            if (!arg) { perror("malloc"); exit(1); }
            *arg = i;
            pthread_t tid;
            if (pthread_create(&tid, NULL, adc_loop, arg) != 0) {
                perror("Failed to create adc thread");
                free(arg);
                exit(1);
            }
            pthread_detach(tid);
            printf("Created adc pthread for port: %d!\n", portIn);
#endif
            return i;
        }
    }

    printf("Ran out of adc ports should not be more than %d\n", ADC_NUM);
    Sleep(50);
    exit(1);
}

JNIEXPORT int JNICALL Java_K22ADC0Elm_adcPort(JNIEnv *env, jobject obj, jint portIn)
{
    createAdcThread(portIn);
}

JNIEXPORT void JNICALL Java_K22ADC0Elm_registerCallback(JNIEnv *env, jobject thisObj, jint port_index)
{
     if (port_index < 0 || port_index >= ADC_NUM) {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (!jvm)
    {
        (*env)->GetJavaVM(env, &jvm);
    }

    if (adc_jinst[port_index] == NULL) {
        adc_jinst[port_index] = (*env)->NewGlobalRef(env, thisObj);
        printf("Registered ADC Java object for port %d\n", port_index);
    } else {
        printf("ADC  already registered!!!, check for conflicting ADC %d in circuit!\n", port_index);
        exit(1);
    }
}

JNIEXPORT void JNICALL Java_K22ADC0Elm_unregisterCallback(JNIEnv *env, jobject obj, jint port_index)
{
    if (port_index < 0 || port_index >= ADC_NUM) {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (adc_jinst[port_index] != NULL)
    {
        (*env)->DeleteGlobalRef(env, adc_jinst[port_index]);
        adc_jinst[port_index] = NULL;
        printf("unregistered ADC Java object for port %d\n", port_index);
    }
}
