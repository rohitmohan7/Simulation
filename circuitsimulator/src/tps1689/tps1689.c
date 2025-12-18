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

#define TEST_ADDR 0x7EU

// commands 
#define READ_VIN 0x88
#define READ_VOUT 0x8B
#define READ_IIN 0x89

enum
{
    I2C_STOP = 1,
    I2C_REPEATED_START,
    I2C_ACK,
    I2C_NACK
};

enum {
    READ_WRITE_BYTE,
    READ_BYTE,
    SEND_BYTE,
    READ_WORD,
    READ_WRITE_WORD
    // TBD Block read
};

unsigned int cmd_type (unsigned int cmd) {
    switch (cmd) {
    case READ_VIN:
    case READ_VOUT:
    case READ_IIN:
        return READ_WORD;
    default:
        printf("INVALID CMD: %d\n", cmd);
    }
    return 0;
}

// Define the Efuse struct
struct Efuse {
    // Add members to this struct as necessary
    uint8_t addr;  // Example member, modify as needed
    bool recv;
    uint8_t command_id;
    uint8_t xmit_count;
    
    // values
    uint16_t Vin;
    uint16_t Vout;
    uint16_t VinCurr;

    // maybe we pass as a struct ?
    double VinJava;
    double VoutJava;
    double VinCurrJava;
};

#define MAX_EFUSE 100  // Define the size of the efuses array

// Declare variables
static struct Efuse efuses[MAX_EFUSE];  // Array of Efuse structs
static unsigned int efuseSize = 0;  // Size of efuses
static struct Efuse *currEfuse = NULL;  // Pointer to current Efus

static SOCKET serial_sock;

unsigned int get_m() {
    switch (currEfuse->command_id)
    {
    case READ_VIN:
    case READ_VOUT:
        return 1166;
    default:
        return 0;
    }
}

int get_b()
{
    switch (currEfuse->command_id)
    {
    case READ_VIN:
    case READ_VOUT:
        return 0;
    default:
        return 0;
    }
}

int get_R()
{
    switch (currEfuse->command_id)
    {
    case READ_VIN:
    case READ_VOUT:
        return -2;
    default:
        return 0;
    }
}

uint16_t getRegVal(bool update) {
    
    switch (currEfuse->command_id)
    {
    case READ_VIN:
        if (update) {
            int m = get_m();
            int b = get_b();
            int R = get_R();
            uint16_t fY = ((m * currEfuse->VinJava) + b) * pow(10, R);
            // send computed value
            currEfuse->Vin = fY; // prevent inadvert update!
        }
        return currEfuse->Vin;
    case READ_VOUT:
        if (update)
        {
            int m = get_m();
            int b = get_b();
            int R = get_R();
            uint16_t fY = ((m * currEfuse->VoutJava) + b) * pow(10, R);
            // send computed value
            currEfuse->Vout = fY; // prevent inadvert update! 
        }
        return currEfuse->Vout;
    case READ_IIN:
        if (update)
        {
            // formula missing for IIN?
            //uint16_t fY = ((m * currEfuse->VinCurrJava) + b) * pow(10, R);
            // send computed value
           // currEfuse->VinCurr = fY; // prevent inadvert update!

            currEfuse->VinCurr = (int)round(currEfuse->VinCurrJava);
        }
        return currEfuse->VinCurr;
    default:
        return 0;
    }
}

uint8_t getLowByte()
{
    return (uint8_t)(getRegVal(true) & 0x00FF);
}

uint8_t getHighByte()
{
    return (uint8_t)(getRegVal(false) >> 8);
}

#pragma comment(lib, "ws2_32.lib")

void monitor_proc(uint8_t val) {
    
}

// Function to handle receiving data from monitor socket asynchronously
DWORD WINAPI monitor_receive_thread(LPVOID param) {
    SOCKET monitor_sock = *((SOCKET*)param);
    unsigned char buffer[10];
    int bytes_received;

    while (1) {
        bytes_received = recv(monitor_sock, buffer, 1, 0);
        if (bytes_received == SOCKET_ERROR) {
            printf("[Monitor] Error receiving data: %d\n", WSAGetLastError());
            exit(1);
        }
        
        if (currEfuse == NULL)
        {
            printf("[Monitor] error: recieved stopt but no active I2C\n");
            exit(1);
        }

        if (bytes_received > 1) {
            printf("[Monitor] error recieved more than 1 byte: %d!\n", bytes_received);
            exit(1);
        }

        if (bytes_received == 1) {
            buffer[bytes_received] = '\0';  // Null-terminate the received data
            printf("[Monitor] Received: %d, size: %d\n", buffer[0], bytes_received);
            uint8_t val = buffer[0];
            switch (val) {
            case I2C_STOP:
            case I2C_REPEATED_START:
                EnterCriticalSection(&cs);
                currEfuse = NULL; // let it readdress!
                                  // currEfuse->xmit_count = 0; for stop?
                LeaveCriticalSection(&cs);
                break;
            case I2C_ACK:
                EnterCriticalSection(&cs);
                if (currEfuse->recv)
                {
                    printf("SLAVE RECIEVED ACK WHILE RECIEVING!\n");
                    exit(1);
                }

                switch (cmd_type(currEfuse->command_id))
                {
                case READ_WORD:

                    if (currEfuse->xmit_count == 2)
                    {
                        // send low byte
                        // send an ack
                        uint8_t byte_to_send = getHighByte(); // any byte you want to send
                        send(serial_sock, (const char *)&byte_to_send, 1, 0);
                        currEfuse->xmit_count++;
                    }
                    else
                    {
                        printf("[Monitor] Invalid xmit count on slave address match tx: %d?\n", currEfuse->xmit_count);
                        exit(1);
                    }

                    break;
                default:
                    printf("[Monitor] unkown command type for cmd: %d?\n", currEfuse->command_id);
                    exit(1);
                }
                LeaveCriticalSection(&cs);
                break;
            case I2C_NACK:
                EnterCriticalSection(&cs);
                if (currEfuse->recv)
                {
                    printf("SLAVE RECIEVED ACK WHILE RECIEVING!\n");
                    exit(1);
                }
                // CHECK?
                // currEfuse->recv = false;
                currEfuse->xmit_count = 0;
                LeaveCriticalSection(&cs);
                break;
            default:
                printf("[Monitor] error: Unkown Signal!!!\n");
                exit(1);
            }

        } else {
            printf("[Monitor] Broke from read with zero bytes?\n");
            exit(1);
        }
    }

    return 0;
}

SOCKET connect_with_retry(const char *host, int port, const char *name) {
    SOCKET sock;
    struct sockaddr_in server;
    
    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET) {
        printf("[%s] Socket creation failed. Error Code: %d\n", name, WSAGetLastError());
        exit(1);
    }

    server.sin_addr.s_addr = inet_addr(host);
    server.sin_family = AF_INET;
    server.sin_port = htons(port);

    printf("[%s] Connecting to %s:%d...\n", name, host, port);

    while (connect(sock, (struct sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        //printf("[%s] Waiting for server...\n", name);
        Sleep(1000);  // Wait 1 second before retry
    }

    printf("[%s] Connected successfully!\n", name);
    return sock;
}

#define I2C_A1_AD_MASK                           (0xFEU)
#define I2C_A1_AD_SHIFT                          (1U)
#define I2C_A1_GET_AD(val) (((val) & I2C_A1_AD_MASK) >> I2C_A1_AD_SHIFT)
#define RESP_SLP 50

int main() {
    InitializeCriticalSection(&cs);
    WSADATA wsa;
    SOCKET monitor_sock;
    DWORD thread_id;  

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("WSAStartup failed. Error Code: %d\n", WSAGetLastError());
        exit(1);
    }

    // Connect to both sockets with retry
    serial_sock = connect_with_retry("127.0.0.1", 4444, "I2C");
    monitor_sock = connect_with_retry("127.0.0.1", 4445, "I2CSignal");


    // Create a thread for asynchronous receiving on the monitor socket
    HANDLE monitor_thread = CreateThread(NULL, 0, monitor_receive_thread, &monitor_sock, 0, &thread_id);
    if (monitor_thread == NULL) {
        printf("Failed to create monitor receive thread. Error Code: %d\n", GetLastError());
        exit(1);
    }

    // for testing should be written to by esim
#if 0 
    efuses[0].addr = TEST_ADDR;
    efuses[0].command_id = 0x0;
    efuses[0].recv = false;
    efuses[0].xmit_count = 0;
    efuses[0].Vin = 28;
    efuseSize = 1;
#endif
    while (true) {
        unsigned char buffer[10];
        int bytes = recv(serial_sock, buffer, 1, 0);
        if (bytes > 1) {
            printf("[Serial] error recieved more than 1 byte!\n");
            exit(1);
        }

        if (bytes == 1) {
           // buffer[bytes] = '\0';
            printf("[Serial] Received: %d, size: %d\n", buffer[0], bytes);
            uint8_t val = buffer[0];
            bool wait = true;
            while (wait) {
                wait = false;
                EnterCriticalSection(&cs);
                if (currEfuse == NULL) { // START + ADDR
                    for (int i=0; i<efuseSize; i++) {
                        if (efuses[i].addr == I2C_A1_GET_AD(val)) {
                            printf("[Serial] Addr Match!\n");
                            currEfuse = &efuses[i];
                        
                            if (val & 1) {
                                currEfuse->recv = false;
                            } else {
                                currEfuse->recv = true; // slave recv
                            }
                        
                            // send an ack
                            uint8_t byte_to_send = I2C_ACK; // any byte you want to send
                            send(monitor_sock, (const char *)&byte_to_send, 1, 0);
                            Sleep(RESP_SLP);
                        
                            if (!currEfuse->recv) {
                                printf("Master expecting data from slave!\n");
                                switch (cmd_type(currEfuse->command_id))
                                {
                                case READ_WORD:
                                
                                    if (currEfuse->xmit_count == 1) {
                                        // send low byte
                                        // send an ack
                                        uint8_t byte_to_send = getLowByte(); // any byte you want to send
                                        send(serial_sock, (const char *)&byte_to_send, 1, 0);
                                        currEfuse->xmit_count++;
                                    } else {
                                        printf("[Serial] Invalid xmit count on slave address match tx: %d?\n", currEfuse->xmit_count);
                                        exit(1);
                                    }
                                    
                                    break;
                                default:
                                    printf("[Serial] unkown command type for cmd: %d?\n", currEfuse->command_id);
                                    exit(1);
                                }
                            }
                        }
                    }
                } else {
                    if (currEfuse->recv) { 
                        // TBD PEC Byte
                        switch(currEfuse->xmit_count) {
                            case 0: // first is always subaddress
                            currEfuse->command_id = val;
                            break;
                        }
                        currEfuse->xmit_count++;
                        // send an ack
                        uint8_t byte_to_send = I2C_ACK; // any byte you want to send
                        send(monitor_sock, (const char *)&byte_to_send, 1, 0);
                    } else {
                        printf("[Serial] Slave rx while tx, waiting!\n");
                        //wait = true;
                        //exit(1);
                        //Sleep(1);
                        wait = true;
                    }
                }
                LeaveCriticalSection(&cs);
            }
        } else {
            printf("[Serial] Broke from read with zero bytes?\n");
            exit(1);
        }
    }

    // Cleanup
    DeleteCriticalSection(&cs);
    closesocket(serial_sock);
    closesocket(monitor_sock);
    WSACleanup();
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
            HANDLE monitor_thread = CreateThread(NULL, 0, mainloop, NULL, 0, NULL);
            if (monitor_thread == NULL) {
                printf("Failed to create main thread loop: %d\n", GetLastError());
            }
            break;

        case DLL_THREAD_ATTACH:
        case DLL_THREAD_DETACH:
        case DLL_PROCESS_DETACH:
            break;
    }
    return TRUE;
}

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
