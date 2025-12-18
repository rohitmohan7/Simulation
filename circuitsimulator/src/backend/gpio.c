#include "gpio.h"

#ifndef _WIN32
#include <pthread.h>
#include <stdlib.h>
#endif

uint8_t reverseBits(uint8_t b)
{
    b = (b & 0xF0) >> 4 | (b & 0x0F) << 4;
    b = (b & 0xCC) >> 2 | (b & 0x33) << 2;
    b = (b & 0xAA) >> 1 | (b & 0x55) << 1;
    return b;
}

void callSetGpioValCallback(int port_index, int pin, jboolean newVal)
{
    if (pin < 0 || pin >= MAX_PINS)
    {
        printf("INVALID pin INDEX registerCallback!\n");
        exit(1);
    }

    if (port_index < 0 || port_index >= GPIO_NUM)
    {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (gpio_jinst[port_index][pin] == NULL)
    {
        printf("callOutCallback ignored GPIO port %d pin not registered! check if pin %d exists in circuit!\n", port_index, pin);
        return; // should we exit ?
    }

    JNIEnv *env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);

    jclass cls = (*env)->GetObjectClass(env, gpio_jinst[port_index][pin]);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    // Get method ID: void onOutChanged(boolean)
    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "onValChanged", "(Z)V");
    if (!callbackMethod)
    {
        callbackMethod = (*env)->GetMethodID(env, cls, "arincOut", "(I)Z");
        if (!callbackMethod)
        {
            printf("Failed to find onValChanged & arincOut method in Java object\n");
            Sleep(50);
            exit(1);
        }
        // process ARINC TODO Should it
        if (newVal == JNI_TRUE)
        { // ignore zeros
            // Call the method, passing the pin number
            jboolean result = (*env)->CallBooleanMethod(env, gpio_jinst[port_index][pin], callbackMethod, pin);
            if (result == JNI_TRUE)
            {
                arincOut |= (1U << arincIndex);
            }
            arincIndex++;

            if (arincIndex > 31)
            {

                // Extract Label (bits 1–8): lower 8 bits
                uint8_t label = reverseBits((arincOut & 0xFF));
                // Extract SDI (bits 9–10): shift right 8, mask 2 bits
                // uint8_t sdi = (arincOut >> 8) & 0x3;

                // Extract Data (bits 11–28): shift right 10, mask 18 bits
                uint32_t data = (arincOut >> 10) & 0x3FFFF; // 18 bits

                // Extract SSM (bits 29–30): shift right 28, mask 2 bits
                uint8_t ssm = (arincOut >> 29) & 0x3;

                // Extract Parity (bit 31): MSB
                // uint8_t parity = (arincOut >> 31) & 0x1;

                // printf("Recieved arinc word: %u\n", arincOut);
                callbackMethod = (*env)->GetMethodID(env, cls, "arincPut", "(III)V");
                if (!callbackMethod)
                {
                    printf("Failed to find onValChanged & arincOut method in Java object\n");
                    Sleep(50);
                    exit(1);
                }
                // Call the Java method
                (*env)->CallVoidMethod(env, gpio_jinst[port_index][pin], callbackMethod, (jint)label, (jint)data, (jint)ssm);

                arincOut = 0;
                arincIndex = 0;
            }
        }

        return;
    }

    // Call the Java method
    (*env)->CallVoidMethod(env, gpio_jinst[port_index][pin], callbackMethod, newVal);
}

void callSetGpioTypeCallback(int port_index, int pin, jboolean newVal)
{
    if (pin < 0 || pin >= MAX_PINS)
    {
        printf("INVALID pin INDEX registerCallback!\n");
        exit(1);
    }

    if (port_index < 0 || port_index >= GPIO_NUM)
    {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (gpio_jinst[port_index][pin] == NULL)
    {
        printf("callOutCallback ignored GPIO port %d pin not registered! check if pin %d exists in circuit!\n", port_index, pin);
        return; // should we exit ?
    }

    JNIEnv *env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);

    jclass cls = (*env)->GetObjectClass(env, gpio_jinst[port_index][pin]);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    // Get method ID: void onOutChanged(boolean)
    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "setOutput", "(Z)V");
    if (!callbackMethod)
    {
        if (newVal == JNI_FALSE)
        { // if legacy disable pull
            callbackMethod = (*env)->GetMethodID(env, cls, "setPull", "(I)V");
            if (callbackMethod)
            {
                (*env)->CallVoidMethod(env, gpio_jinst[port_index][pin], callbackMethod, JAVA_PULL_DISABLE);
            }
        }

        return;
    }

    // Call the Java method
    (*env)->CallVoidMethod(env, gpio_jinst[port_index][pin], callbackMethod, newVal);
}

void callSetGpioPullCallback(int port_index, int pin, jint newVal)
{
    if (pin < 0 || pin >= MAX_PINS)
    {
        printf("INVALID pin INDEX registerCallback!\n");
        exit(1);
    }

    if (port_index < 0 || port_index >= GPIO_NUM)
    {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (gpio_jinst[port_index][pin] == NULL)
    {
        printf("callOutCallback ignored GPIO port %d pin not registered! check if pin %d exists in circuit!\n", port_index, pin);
        return; // should we exit ?
    }

    JNIEnv *env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);

    jclass cls = (*env)->GetObjectClass(env, gpio_jinst[port_index][pin]);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    // Get method ID: void onOutChanged(boolean)
    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "setPull", "(I)V");
    if (!callbackMethod)
    {
        printf("Failed to find setPull method in Java object\n");
        Sleep(50);
        exit(1);
    }

    // Call the Java method
    (*env)->CallVoidMethod(env, gpio_jinst[port_index][pin], callbackMethod, newVal);
}

/*gpio_port is only read to by this thread*/
/* Thread signatures differ between Windows and pthreads */
#ifdef _WIN32
DWORD WINAPI gpio_loop(LPVOID param)
#else
void* gpio_loop(void* param)
#endif
{
    int port_index = *((int *)param);
#ifndef _WIN32
    free(param); /* free heap-allocated arg from createGpioThread */
#endif
    int port = gpio_port[port_index];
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

    printf("GPIO Connect %d...\n", port);

    while (connect(sock, (struct sockaddr *)&server, sizeof(server)) == SOCKET_ERROR)
    {
        // printf("[%s] Waiting for server...\n", name);
        Sleep(1000); // Wait 1 second before retry
    }

    gpio_sock[port_index] = sock;
    printf("[%d] Connected successfully!\n", port);
    unsigned char buffer[10];
    // run GPIO loop !
    while (true)
    {
        int bytes = recv(sock, buffer, 1, 0);

        if (bytes == 1)
        {
            uint8_t val = buffer[0];
            uint8_t pin = (val & 0x1F);
            uint8_t config = (val >> 5) & 0x03;

            switch (config)
            {
            case GPIO_PULL_ENABLE:
                if ((val >> 7) & 0x01)
                {
                    // printf ("Pull up request!\n");
                    callSetGpioPullCallback(port_index, pin, JAVA_PULL_UP);
                }
                else
                {
                    // printf("Pull down request!\n");
                    callSetGpioPullCallback(port_index, pin, JAVA_PULL_DOWN);
                }
                break;

            case GPIO_PULL_DISABLE:
                // printf ("Pull Disable request!\n");
                callSetGpioPullCallback(port_index, pin, JAVA_PULL_DISABLE);
                break;
            case GPIO_VALUE:
                if ((val >> 7) & 0x01)
                {
                    callSetGpioValCallback(port_index, pin, JNI_TRUE);
                }
                else
                {
                    callSetGpioValCallback(port_index, pin, JNI_FALSE);
                }
                break;
            default: // Select In/Out
                if ((val >> 7) & 0x01)
                {
                    // printf("GPIO pin %d is output", pin);
                    // callSetGpioPullCallback(port_index, pin, JAVA_PULL_DISABLE);
                    callSetGpioTypeCallback(port_index, pin, JNI_FALSE);
                }
                else
                {
                    // printf("GPIO pin %d is input", pin);
                    callSetGpioTypeCallback(port_index, pin, JNI_TRUE);
                }
                break;
            }

            // check for resistor pull up/down
            // printf("[GPIO: %d] recieved pin %d !\n", port_index, pin);
        }
        else
        {
            printf("[GPIO: %d] error recieved %d bytes!\n", port_index, bytes);
            exit(1);
        }
    }

#ifdef _WIN32
    return 0;
#else
    return NULL;
#endif
}

/*gpio_port is only written to by this thread*/
int createGpioThread(int portIn)
{
    // TBD handle removal/delete of port?
    for (int i = 0; i < GPIO_NUM; i++)
    {
        if (gpio_port[i] == portIn)
        {
            printf("GPIO Port %d already created!\n", portIn);
            return i;
        }

        if (gpio_port[i] == 0)
        {
            // init to nulls
            for (int j = 0; j < MAX_PINS; j++)
            {
                atomic_store(&gpio_jinst[i][j], NULL);
            }

            gpio_port[i] = portIn;
#ifdef _WIN32
            HANDLE gpio_thread = CreateThread(NULL, 0, gpio_loop, &i, 0, NULL);
            if (gpio_thread == NULL)
            {
                printf("Failed to create gpio thread. Error Code: %d\n", GetLastError());
                Sleep(50);
                exit(1);
            }
            printf("Created GPIO thread for port: %d!\n", portIn);
#else
            /* allocate arg on heap to avoid &i stack-address bug */
            int *arg = malloc(sizeof(int));
            if (!arg) { perror("malloc"); exit(1); }
            *arg = i;
            pthread_t tid;
            if (pthread_create(&tid, NULL, gpio_loop, arg) != 0) {
                perror("Failed to create gpio thread");
                free(arg);
                exit(1);
            }
            pthread_detach(tid);
            printf("Created GPIO pthread for port: %d!\n", portIn);
#endif
            return i;
        }
    }

    printf("Ran out of GPIO ports should not be more than %d\n", GPIO_NUM);
    Sleep(50);
    exit(1);
}

void sendGpio(int port_index, int index, bool val)
{
    if (gpio_sock[port_index] == SOCKET_ERROR)
    {
        // printf("Ignoring GPIO send sock is not connected!\n");
        return;
    }

    uint8_t byte_to_send = 0;       // any byte you want to send
    byte_to_send |= (index & 0x1F); // Mask with 0x1F to ensure only the first 5 bits are used

    // Set the 6th bit based on the boolean value (val)
    if (val)
    {
        byte_to_send |= 0x20; // Set the 6th bit (0x20 = 0b00100000)
    }
    else
    {
        byte_to_send &= ~0x20; // Clear the 6th bit (if val is false)
    }

    send(gpio_sock[port_index], (const char *)&byte_to_send, 1, 0);
}

#define ARINC_IN_MAX 10

struct arincLoopParams
{
    int portA_index;
    int portB_index;
    int pinA;
    int pinB;
};

static _Atomic uint32_t arincIn[ARINC_IN_MAX] = {0};
static const int Arinc_Out_Sleep = 1; // check ?

/* arinc_loop: thread signature conditional */
#ifdef _WIN32
DWORD WINAPI arinc_loop(LPVOID param) // start a thread to send Arinc words to HW
{
    struct arincLoopParams params = *((struct arincLoopParams *)param);
#else
void* arinc_loop(void* param) // start a thread to send Arinc words to HW
{
    struct arincLoopParams params = *((struct arincLoopParams *)param);
    free(param);
#endif
    // check arinc count?

    while (true)
    {

        while (gpio_sock[params.portA_index] == SOCKET_ERROR ||
               gpio_sock[params.portA_index] == SOCKET_ERROR)
        {
            Sleep(200);
        }

        for (int i = 0; i < ARINC_IN_MAX; i++)
        {
            uint32_t arincWord = arincIn[i];
            if (arincWord == 0x0)
            {
                break;
            }

            for (int32_t j = 0; j < 32; j++)
            {
                // Wait for the timer to fire
                Sleep(Arinc_Out_Sleep);

                // Set the output
                if (arincWord & 0x01)
                {
                    sendGpio(params.portA_index, params.pinA, true);
                    // GPIOD->PSOR = (1 << 1);
                }
                else
                {
                    sendGpio(params.portB_index, params.pinB, true);
                    // GPIOD->PSOR = (1 << 2);
                }

                Sleep(Arinc_Out_Sleep);

                // Clear the output ReturnToZero
                // GPIOD->PCOR = ((1 << 1) | (1 << 2));
                sendGpio(params.portA_index, params.pinA, false);
                sendGpio(params.portB_index, params.pinB, false);

                // Shift the data by 1 bit
                arincWord = arincWord >> 1;
            }
        }

        Sleep(15); // sleep 15 milliseconds
    }

#ifdef _WIN32
    return 0;
#else
    return NULL;
#endif
}

JNIEXPORT int JNICALL Java_Arinc429Rx_setArinc(JNIEnv *env, jobject obj, jint portA_index, jint portB_index, jint arincInCount, jint pinA, jint pinB, jint label, jint sdi, jint data, jint ssm, jboolean parity)
{
    if (arincInCount >= ARINC_IN_MAX)
    {
        printf("Max Arinc Rx!:\n");
        exit(1);
    }
    if (portA_index < 0 || portA_index >= GPIO_NUM)
    {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }
    if (portB_index < 0 || portB_index >= GPIO_NUM)
    {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    arincIn[arincInCount] = 0x00000000;
    arincIn[arincInCount] |= ((ssm & 0x03) << 29);
    arincIn[arincInCount] |= ((data & 0x7FFFF) << 10);
    arincIn[arincInCount] |= ((sdi & 0x03) << 8);

    // Have to reverse the label
    for (int32_t i = 0; i < 8; i++)
    {
        if (label & (1 << (7 - i)))
        {
            arincIn[arincInCount] |= (1 << i);
        }
    }

    if (parity)
    {
        arincIn[arincInCount] |= 0x80000000;
    }

    if (arincInCount == 0)
    {
        if (pinA < 0 || pinA >= MAX_PINS)
        {
            printf("INVALID Arinc A pin INDEX Arinc out!\n");
            exit(1);
        }

        if (pinB < 0 || pinB >= MAX_PINS)
        {
            printf("INVALID Arinc B pin INDEX Arinc out!\n");
            exit(1);
        }
        struct arincLoopParams *params = NULL;
#ifdef _WIN32
        struct arincLoopParams params_stack = {portA_index, portB_index, pinA, pinB};
        HANDLE arinc_thread = CreateThread(NULL, 0, arinc_loop, &params_stack, 0, NULL);
        if (arinc_thread == NULL)
        {
            printf("Failed to create arinc thread. Error Code: %d\n", GetLastError());
            Sleep(50);
            exit(1);
        }
        printf("Created arinc thread!\n");
#else
        /* allocate params on heap for pthread */
        params = malloc(sizeof(*params));
        if (!params) { perror("malloc"); exit(1); }
        params->portA_index = portA_index;
        params->portB_index = portB_index;
        params->pinA = pinA;
        params->pinB = pinB;
        pthread_t tid;
        if (pthread_create(&tid, NULL, arinc_loop, params) != 0) {
            perror("Failed to create arinc thread");
            free(params);
            exit(1);
        }
        pthread_detach(tid);
        printf("Created arinc pthread!\n");
#endif
    }
    arincInCount++;
}

/* Assumption is both these functions cant be called at the same time! */
JNIEXPORT int JNICALL Java_LogicInputElm_gpioPort(JNIEnv *env, jobject obj, jint portIn)
{
    createGpioThread(portIn);
}

JNIEXPORT int JNICALL Java_LogicOutputElm_gpioPort(JNIEnv *env, jobject obj, jint portIn)
{
    createGpioThread(portIn);
}

JNIEXPORT int JNICALL Java_LogicElem_gpioPort(JNIEnv *env, jobject obj, jint portIn)
{
    createGpioThread(portIn);
}

JNIEXPORT int JNICALL Java_Arinc429Tx_gpioPort(JNIEnv *env, jobject obj, jint portIn)
{
    createGpioThread(portIn);
}

JNIEXPORT int JNICALL Java_Arinc429Rx_gpioPort(JNIEnv *env, jobject obj, jint portIn)
{
    createGpioThread(portIn);
}

JNIEXPORT void JNICALL Java_LogicOutputElm_sendGpio(JNIEnv *env, jobject obj, jint port_index, jint pin, jboolean val)
{
    sendGpio(port_index, pin, val);
}

JNIEXPORT void JNICALL Java_LogicElem_sendGpio(JNIEnv *env, jobject obj, jint port_index, jint pin, jboolean val)
{
    sendGpio(port_index, pin, val);
}

JNIEXPORT void JNICALL Java_LogicOutputElm_registerCallback(JNIEnv *env, jobject thisObj, jint port_index, jint pin)
{
    if (pin < 0 || pin >= MAX_PINS)
    {
        printf("INVALID pin INDEX registerCallback!: %d\n", pin);
        exit(1);
    }

    if (port_index < 0 || port_index >= GPIO_NUM)
    {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (!jvm)
    {
        (*env)->GetJavaVM(env, &jvm);
    }

    if (gpio_jinst[port_index][pin] == NULL)
    {
        gpio_jinst[port_index][pin] = (*env)->NewGlobalRef(env, thisObj);
        printf("Registered GPIO Java object for pin %d, port %d\n", pin, port_index);
    }
    else
    {
        printf("GPIO pin already registered!!!, check for conflicting pin %d in GPIO %d in circuit!\n", pin, port_index);
        exit(1);
    }
}

JNIEXPORT void JNICALL Java_LogicOutputElm_unregisterCallback(JNIEnv *env, jobject obj, jint port_index, jint pin)
{
    if (pin < 0 || pin >= MAX_PINS)
    {
        printf("INVALID pin INDEX registerCallback: %d!\n", pin);
        exit(1);
    }

    if (port_index < 0 || port_index >= GPIO_NUM)
    {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (gpio_jinst[port_index][pin] != NULL)
    {
        (*env)->DeleteGlobalRef(env, gpio_jinst[port_index][pin]);
        gpio_jinst[port_index][pin] = NULL;
        printf("unregistered GPIO Java object for pin %d, port %d\n", pin, port_index);
    }
}

JNIEXPORT void JNICALL Java_LogicElem_registerCallback(JNIEnv *env, jobject thisObj, jint port_index, jint pin)
{
    if (pin < 0 || pin >= MAX_PINS)
    {
        printf("INVALID pin INDEX registerCallback!: %d\n", pin);
        exit(1);
    }

    if (port_index < 0 || port_index >= GPIO_NUM)
    {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (!jvm)
    {
        (*env)->GetJavaVM(env, &jvm);
    }

    if (gpio_jinst[port_index][pin] == NULL)
    {
        gpio_jinst[port_index][pin] = (*env)->NewGlobalRef(env, thisObj);
        printf("Registered GPIO Java object for pin %d, port %d\n", pin, port_index);
    }
    else
    {
        printf("GPIO pin already registered!!!, check for conflicting pin %d in GPIO %d in circuit!\n", pin, port_index);
        exit(1);
    }
}

JNIEXPORT void JNICALL Java_LogicElem_unregisterCallback(JNIEnv *env, jobject obj, jint port_index, jint pin)
{
    if (pin < 0 || pin >= MAX_PINS)
    {
        printf("INVALID pin INDEX registerCallback!\n");
        exit(1);
    }

    if (port_index < 0 || port_index >= GPIO_NUM)
    {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (gpio_jinst[port_index][pin] != NULL)
    {
        (*env)->DeleteGlobalRef(env, gpio_jinst[port_index][pin]);
        gpio_jinst[port_index][pin] = NULL;
        printf("unregistered GPIO Java object for pin %d, port %d\n", pin, port_index);
    }
}

JNIEXPORT void JNICALL Java_LogicInputElm_registerCallback(JNIEnv *env, jobject thisObj, jint port_index, jint pin)
{
    if (pin < 0 || pin >= MAX_PINS)
    {
        printf("INVALID pin INDEX registerCallback!\n");
        exit(1);
    }

    if (port_index < 0 || port_index >= GPIO_NUM)
    {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (!jvm)
    {
        (*env)->GetJavaVM(env, &jvm);
    }

    if (gpio_jinst[port_index][pin] == NULL)
    {
        gpio_jinst[port_index][pin] = (*env)->NewGlobalRef(env, thisObj);
        printf("Registered GPIO Java object for pin %d, port %d\n", pin, port_index);
    }
    else
    {
        printf("GPIO pin already registered!!!, check for conflicting pin %d in GPIO %d in circuit!\n", pin, port_index);
        exit(1);
    }
}

JNIEXPORT void JNICALL Java_LogicInputElm_unregisterCallback(JNIEnv *env, jobject obj, jint port_index, jint pin)
{
    if (pin < 0 || pin >= MAX_PINS)
    {
        printf("INVALID pin INDEX registerCallback!\n");
        exit(1);
    }

    if (port_index < 0 || port_index >= GPIO_NUM)
    {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (gpio_jinst[port_index][pin] != NULL)
    {
        (*env)->DeleteGlobalRef(env, gpio_jinst[port_index][pin]);
        gpio_jinst[port_index][pin] = NULL;
        printf("unregistered GPIO Java object for pin %d, port %d\n", pin, port_index);
    }
}

JNIEXPORT void JNICALL Java_Arinc429Tx_registerCallback(JNIEnv *env, jobject thisObj, jint port_index, jint pin)
{
    if (pin < 0 || pin >= MAX_PINS)
    {
        printf("INVALID pin INDEX registerCallback!\n");
        exit(1);
    }

    if (port_index < 0 || port_index >= GPIO_NUM)
    {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (!jvm)
    {
        (*env)->GetJavaVM(env, &jvm);
    }

    if (gpio_jinst[port_index][pin] == NULL)
    {
        gpio_jinst[port_index][pin] = (*env)->NewGlobalRef(env, thisObj);
        printf("Registered GPIO Java object for pin %d, port %d\n", pin, port_index);
    }
    else
    {
        printf("GPIO pin already registered!!!, check for conflicting pin %d in GPIO %d in circuit!\n", pin, port_index);
        exit(1);
    }
}

JNIEXPORT void JNICALL Java_Arinc429Tx_unregisterCallback(JNIEnv *env, jobject obj, jint port_index, jint pin)
{
    if (pin < 0 || pin >= MAX_PINS)
    {
        printf("INVALID pin INDEX registerCallback!\n");
        exit(1);
    }

    if (port_index < 0 || port_index >= GPIO_NUM)
    {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (gpio_jinst[port_index][pin] != NULL)
    {
        (*env)->DeleteGlobalRef(env, gpio_jinst[port_index][pin]);
        gpio_jinst[port_index][pin] = NULL;
        printf("unregistered GPIO Java object for pin %d, port %d\n", pin, port_index);
    }
}
