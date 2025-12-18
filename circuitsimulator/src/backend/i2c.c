#include "i2c.h"

int i2c_port[I2C_NUM]= {0};
I2c_bus i2c_buses[I2C_NUM] = {0};
SOCKET i2c_serial_sock[I2C_NUM] = {SOCKET_ERROR, SOCKET_ERROR};

#ifndef _WIN32
#include <pthread.h>
#include <stdlib.h>
#endif

#define I2C_UNIX_PATH "/tmp/i2c"

void send_signal_to_serial(uint8_t value, I2c_bus *i2c_bus)
{
    uint8_t byte_to_send = (0b01000000) | (value & 0x3F);
    send(i2c_serial_sock[i2c_bus->index], (const char *)&byte_to_send, 1, 0);
}

static uint16_t expand_bits(uint8_t input)
{
    uint16_t result = 0;

    for (int i = 0; i < 8; i++)
    {
        uint8_t bit = (input >> (7 - i)) & 1;
        result <<= 2;

        if (bit)
        {
            result |= 0b11; // represent 1
        }
        else
        {
            result |= 0b00; // represent 0
        }
    }
    return result;
}

void send_to_serial(uint8_t value, I2c_bus *i2c_bus)
{
    uint16_t expanded = expand_bits(value);
    uint8_t buf[2];
    buf[0] = (expanded >> 8) & 0xFF;
    buf[1] = expanded & 0xFF;
    send(i2c_serial_sock[i2c_bus->index], buf, 2, 0);
}

static uint8_t decode_bits(uint16_t encoded)
{
    uint8_t result = 0;
    for (int i = 0; i < 8; i++)
    {
        uint8_t pair = (encoded >> ((7 - i) * 2)) & 0b11; // extract 2 bits
        result <<= 1;
        if (pair == 0b11)
        {
            result |= 1;
        }
        else
        {
            result |= 0;
        }
    }
    return result;
}

int i2c_main(int port_index)
{
    int port = i2c_port[port_index];

    /* WSADATA and WSAStartup only on Windows */
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        printf("WSAStartup failed. Error Code: %d\n", WSAGetLastError());
        exit(1);
    }
#endif

    // Connect to both sockets with retry
    i2c_serial_sock[port_index] = connect_with_retry("127.0.0.1", port, "I2C", I2C_UNIX_PATH);

    uint8_t recv_buff;
    bool recv_buff_val = false;

    //(*jvm)->AttachCurrentThread(jvm, (void **)&i2c_buses[port_index].env, NULL);

    while (true)
    {
        unsigned char buffer[10];
        int bytes = recv(i2c_serial_sock[port_index], (char*)buffer, 1, 0);
        if (bytes > 1)
        {
            printf("[Serial] error recieved more than 1 byte!\n");
            exit(1);
        }

        if (bytes == 1)
        {
            uint8_t val;
            if (!recv_buff_val)
            {
                if ((buffer[0] >> 6) == 0b01)
                { // signal
                    i2c_bus_signal(&i2c_buses[port_index], (buffer[0] & 0x3F));
                }
                else
                {
                    recv_buff = buffer[0];
                    recv_buff_val = true;
                }
                continue;
            }
            else
            {
                uint16_t expanded = ((uint16_t)recv_buff << 8) | buffer[0];
                val = decode_bits(expanded);
                recv_buff_val = false;
            }

#ifdef I2C_DEBUG
            printf("[Serial] Received: %d, size: %d\n", val, bytes);
#endif
            i2c_bus_io(&i2c_buses[port_index], val);
        }
        else
        {
            printf("[Serial] Broke from read with zero bytes?\n");
            exit(1);
        }
    }

    /* Cleanup (won't be reached in current infinite loop) */
    closesocket(i2c_serial_sock[port_index]);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}

/* Thread wrapper: Windows vs pthread signature */
#ifdef _WIN32
DWORD WINAPI i2cloop(LPVOID param)
{
    int port_index = *((int *)param);
    i2c_main(port_index);
    return 0;
}
#else
void* i2cloop(void* param)
{
    int port_index = *((int *)param);
    free(param); /* free heap-allocated arg from createI2cPort */
    i2c_main(port_index);
    return NULL;
}
#endif

int createI2cPort(int portIn)
{
    // TBD handle removal/delete of port?
    for (int i = 0; i < I2C_NUM; i++)
    {
        if (i2c_port[i] == portIn)
        {
            printf("I2C Port %d already created!\n", portIn);
            return i;
        }

        if (i2c_port[i] == 0)
        {
            i2c_port[i] = portIn;
            // create the bus
            i2c_buses[i].index = i; // is there a better way ?
            i2c_bus_init(&i2c_buses[i]);

#ifdef _WIN32
            HANDLE i2c_thread = CreateThread(NULL, 0, i2cloop, &i, 0, NULL);
            if (i2c_thread == NULL)
            {
                printf("Failed to create I2C thread. Error Code: %d\n", GetLastError());
                Sleep(50);
                exit(1);
            }
            printf("Created I2C thread for port: %d!\n", portIn);
#else
            /* allocate arg on heap to avoid &i stack-address bug */
            int *arg = malloc(sizeof(int));
            if (!arg) { perror("malloc"); exit(1); }
            *arg = i;
            pthread_t tid;
            if (pthread_create(&tid, NULL, i2cloop, arg) != 0) {
                perror("Failed to create I2C thread");
                free(arg);
                exit(1);
            }
            pthread_detach(tid);
            printf("Created I2C pthread for port: %d!\n", portIn);
#endif
            return i;
        }
    }

    printf("Ran out of I2C ports should not be more than %d\n", I2C_NUM);
    Sleep(50);
    exit(1);
}

void i2c_backend_io(SOCKET client, char *tokens[], int argc)
{
    if (argc < 3)
    {
        send_fmt(client, "ERR usage: i2c <bus_index> <device_index> ...");
        return;
    }
    char *endptr;
    long bus_index = strtol(tokens[1], &endptr, 0);
    if (*endptr != '\0')
    {
        send_fmt(client, "ERR invalid integer: %s", tokens[1]);
        return;
    }
    if (bus_index < 0 || bus_index >= I2C_NUM)
    {
        send_fmt(client, "ERR Invalid I2C bus index: %d", bus_index);
        return;
    }
    long device_index = strtol(tokens[2], &endptr, 0);
    if (*endptr != '\0')
    {
        send_fmt(client, "ERR invalid integer: %s", tokens[2]);
        return;
    }

    if (device_index < 0 || device_index >= i2c_buses[bus_index].capacity)
    {
        send_fmt(client, "ERR Invalid I2C device index: %d", device_index);
        return;
    }

    I2c_device *i2c_device = &i2c_buses[bus_index].i2c_devices[device_index];

    if (i2c_device->device == NULL)
    {
        send_fmt(client, "ERR No I2C Device at bus_index : %d, device index: %d", bus_index, device_index);
        return;
    }

    i2c_device->backend_io(i2c_device,
                           client, tokens, argc);
}
