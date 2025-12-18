#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>  // For Sleep()
#include <stdbool.h>
#include <stdint.h>
#include <jni.h>
#include <math.h>

CRITICAL_SECTION cs;


#define GPIO_NUM 5

/*
SOCKET connect_with_retry_gpio(int port, const char *name) // instead lets have per GPIO ?
{
    SOCKET sock[GPIO_NUM];
    struct sockaddr_in server;
    const char *host = "127.0.0.1"
    server.sin_addr.s_addr = inet_addr(host);
    server.sin_family = AF_INET;

    for (int i = 0; i< GPIO_NUM; i++) {
        sock[i] = socket(AF_INET, SOCK_STREAM, 0);
        if (sock[i] == INVALID_SOCKET)
        {
            printf("GPIO [%d] Socket creation failed. Error Code: %d\n", i, WSAGetLastError());
            exit(1);
        }
    }
    
    bool connected[GPIO_NUM] = { false, false, false, false, false };
    int port[GPIO_NUM] = {4446, 4447, 4448, 4449, 4450}; // TBD let it set from APP ?

    while (true) { // let thread run trying to connect ?
        for (int i = 0; i < GPIO_NUM; i++)
        {
            server.sin_port = htons(port);

            // printf("[%s] Connecting to GPIO: %d, Port: %d...\n", port);

            if (connect(sock[i], (struct sockaddr *)&server, sizeof(server)) == SOCKET_ERROR)
            {
                // printf("[%s] Waiting for server...\n", name);
                
            }
        }
        Sleep(1000); // Wait 1 second before retry
    }
    printf("[%s] Connected successfully!\n", name);
    return sock;
}
*/

int main() {
    return 0;
}

DWORD WINAPI mainloop(LPVOID param) {
    main();
}

BOOL APIENTRY DllMain(HMODULE hModule,
                      DWORD  ul_reason_for_call,
                      LPVOID lpReserved) {
    switch (ul_reason_for_call) {
        case DLL_PROCESS_ATTACH:
            // Called when the DLL is loaded (e.g., via System.loadLibrary)
            printf("GPIO Dll Attached!\n");
            break;

        case DLL_THREAD_ATTACH:
        case DLL_THREAD_DETACH:
        case DLL_PROCESS_DETACH:
            break;
    }
    return TRUE;
}
#if 0
/* Expectation is emulator is only started after CBs created ! no mutex!!*/
JNIEXPORT jint JNICALL Java_Tps1689_loadCb(JavaVM *vm, void *reserved) {
    int index = efuseSize;

    efuses[index].command_id = 0x0;
    efuses[index].recv = false;
    efuses[index].xmit_count = 0;
    efuses[index].Vin = 28;

    // TBD should be set by sim
    switch (index) {
        case 0:
            efuses[index].addr = 0x40;
            break;
        case 1:
            efuses[index].addr = 0x41;
            break;
        default:
        break;
    }
    
    

    efuseSize++;
    printf("Loaded Cb!, size: %d, addr: %x\n", efuseSize, efuses[index].addr);
    return index; // or whatever version you're targeting
}

// JNI del has problem if not deleted in order of creating!
JNIEXPORT void JNICALL Java_Tps1689_delCb(JNIEnv *env, jobject obj, jint index) {
    if (index < 0 || index >= efuseSize) {
        printf("Invalid index for deletion: %d\n", index);
        return;
    }

    // Shift all elements after `index` to the left
    for (int i = index; i < efuseSize - 1; i++) {
        efuses[i] = efuses[i + 1];
    }

    // Decrease the array size
    efuseSize--;
    printf("removed CbL index: %d, size: %d\n", index, efuseSize);
}

// JNI del has problem if not deleted in order of creating!
JNIEXPORT void JNICALL Java_Tps1689_updateCb(JNIEnv *env, jobject obj, jint index, jdouble Vin, jdouble Vout, jdouble VinCurr)
{
    if (index < 0 || index >= efuseSize) {
        printf("Invalid index for voltage: %d\n", index);
        return;
    }

    EnterCriticalSection(&cs);
    efuses[index].VinJava = Vin;
    efuses[index].VoutJava = Vout;
    efuses[index].VinCurrJava = VinCurr;
    LeaveCriticalSection(&cs);
    //printf("updated CbL index: %d, Vin: %d\n", index, Vin);
}
#endif
int port[GPIO_NUM] = {0, 0, 0, 0, 0};

const char *host = "127.0.0.1";

DWORD WINAPI gpio_loop(LPVOID param) {
    int port = *((int *)param);
    SOCKET sock;
    struct sockaddr_in server;

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET)
    {
        printf("[%d] Socket creation failed. Error Code: %d\n", port, WSAGetLastError());
        exit(1);
    }

    server.sin_addr.s_addr = inet_addr(host);
    server.sin_family = AF_INET;
    server.sin_port = htons(port);

    printf("GPIO Connecting to %s:%d...\n", host, port);

    while (connect(sock, (struct sockaddr *)&server, sizeof(server)) == SOCKET_ERROR)
    {
        // printf("[%s] Waiting for server...\n", name);
        Sleep(1000); // Wait 1 second before retry
    }

    printf("[%d] Connected successfully!\n", port);

    // run GPIO loop !
    while (true) {
        
    }
    
    return 0;
}

JNIEXPORT void JNICALL Java_LogicInputElm_gpioPort(JNIEnv *env, jobject obj, jint portIn)
{
    // TBD handle removal/delete of port?
    for (int i = 0; i < GPIO_NUM; i++) {
        if (port[i] == portIn)
        {
            printf("GPIO Port %d already created!\n", port);
            return;
        }

        if (port[i] == 0) {
            port[i] = portIn;
            HANDLE gpio_thread = CreateThread(NULL, 0, gpio_loop, &portIn, 0, NULL);
            if (gpio_thread == NULL)
            {
                printf("Failed to create gpio thread. Error Code: %d\n", GetLastError());
                Sleep(50);
                exit(1);
            }
            printf("Created GPIO thread for port: %d!\n", portIn);
            return;
        }
    }

    printf("Ran out of GPIO ports should not be more than %d\n", GPIO_NUM);
    Sleep(50);
    exit(1);
}
