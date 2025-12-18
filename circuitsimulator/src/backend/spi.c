#include "spi.h"
#include "backend.h"
#include <time.h>

#ifdef _WIN32
#include <windows.h>

int clock_gettime(int dummy, struct timespec *ts) {
    LARGE_INTEGER freq, counter;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&counter);
    ts->tv_sec  = counter.QuadPart / freq.QuadPart;
    ts->tv_nsec = (long)((counter.QuadPart % freq.QuadPart) * 1e9 / freq.QuadPart);
    return 0;
}
#else
/* On non-Windows, use pthreads for threads and malloc/free for args */
#include <pthread.h>
#include <stdlib.h>
#endif

spi_device spi_devices[SPI_NUM][MAX_PCS] = {0};
/*gpio_port is only read to by this thread*/
// W25Q128JV
// W25Q64FV

enum
{
    DATA_TYPE_PCS_SETTING,
    DATA_TYPE_PCS,
    DATA_TYPE_VALUE,
    DATA_TYPE_UNKOWN = 4
};

int get_pcs_index(uint8_t ptx, uint8_t pin) {
    switch (ptx)
    {
    case 0: // PTA
        if (pin == 0) // SPI0_PCS0
        {
            return 0;
        }
        else
        {
            printf("Unkown spi pin: %d, port index: %d", pin, ptx);
            exit(1);
        }
    case 1: // PTB
        switch (pin)
        {
        case 0: // SPI1_PCS1 (2)
            return 1;
        case 1: // SPI1_PCS0 (2)
        case 2: // SPI2_PCS0(2)
            return 0;
        case 3: // SPI0_PCS5(3)
            return 5;
        default:
            printf("Unkown spi pin: %d, port index: %d", pin, ptx);
            exit(1);
        }
    case 2: // PTC
        switch (pin)
        {
        case 0: // SPI0_PCS4 (2)
            return 4;
        case 1: // SPI0_PCS3(2)
            return 3;
        case 2: // SPI0_PCS2(2)
            return 2;
        case 3: // SPI0_PCS1(2)
            return 1;
        case 4: // SPI0_PCS0(2)
            return 0;
        default:
            printf("Unkown spi pin: %d, port index: %d", pin, ptx);
            exit(1);
        }
    case 3: // PTD
        switch (pin)
        {
        case 0: // SPI0_PCS0 (2)
            return 0;
        case 1: // SPI0_PCS1(2)
            return 1;
        case 2: // SPI0_PCS2(2)
            return 2;
        case 3: // SPI0_PCS3(2)
            return 3;
        case 4: // SPI2_PCS0(2)
            return 0;
        case 5: // SPI2_PCS1(2)
            return 1;
        default:
            printf("Unkown spi pin: %d, port index: %d", pin, ptx);
            exit(1);
        }
    case 4: // PTE
        switch (pin)
        {
        case 0: // UART 1 TX TODO CTS/RTS ? // SPI1_PCS1(2)
            return 1;
        case 1: // SPI1_PCS0(2)
            return 0;
        case 2: // SPI1_PCS2(2)
            return 2;
        case 3: // SPI1_PCS3(2)
            return 3;
        default:
            printf("Unkown spi pin: %d, port index: %d", pin, ptx);
            exit(1);
        }
    default:
        printf("Unkown spi pin: %d, port index: %d", pin, ptx);
        exit(1);
    }
}

int get_spi_index(uint8_t ptx, uint8_t pin) {
    switch (ptx)
    {
    case 0: // PTA
        if (pin == 0) // SPI0_PCS0
        {
            return 0;
        }
        else
        {
            printf("Unkown spi pin: %d, port index: %d", pin, ptx);
            exit(1);
        }
    case 1: // PTB
        switch (pin)
        {
        case 0: // SPI1_PCS1 (2)
        case 1: // SPI1_PCS0 (2)
            return 1;
        case 2: // SPI2_PCS0(2)
            return 2;
        case 3: // SPI0_PCS5(3)
            return 0;
        default:
            printf("Unkown spi pin: %d, port index: %d", pin, ptx);
            exit(1);
        }
    case 2: // PTC
        switch (pin)
        {
        case 0: // SPI0_PCS4 (2)
        case 1: // SPI0_PCS3(2)
        case 2: // SPI0_PCS2(2)
        case 3: // SPI0_PCS1(2)
        case 4: // SPI0_PCS0(2)
            return 0;
        default:
            printf("Unkown spi pin: %d, port index: %d", pin, ptx);
            exit(1);
        }
    case 3: // PTD
        switch (pin)
        {
        case 0: // SPI0_PCS0 (2)
        case 1: // SPI0_PCS1(2)
        case 2: // SPI0_PCS2(2)
        case 3: // SPI0_PCS3(2)
            return 0;
        case 4: // SPI2_PCS0(2)
        case 5: // SPI2_PCS1(2)
            return 2;
        default:
            printf("Unkown spi pin: %d, port index: %d", pin, ptx);
            exit(1);
        }
    case 4: // PTE
        switch (pin)
        {
        case 0: // UART 1 TX TODO CTS/RTS ? // SPI1_PCS1(2)
        case 1: // SPI1_PCS0(2)
        case 2: // SPI1_PCS2(2)
        case 3: // SPI1_PCS3(2)
            return 1;
        default:
            printf("Unkown spi pin: %d, port index: %d", pin, ptx);
            exit(1);
        }
    default:
        printf("Unkown spi pin: %d, port index: %d", pin, ptx);
        exit(1);
    }
}

uint64_t get_elapsed_ns(struct timespec *start) {
    struct timespec end;
    // first send the ticks
    clock_gettime(CLOCK_MONOTONIC, &end);
    // compute elapsed
    uint64_t elapsed_ns = (uint64_t)(end.tv_sec - start->tv_sec) * 1000000000ULL
                    + (end.tv_nsec - start->tv_nsec);
    // reset start time
    clock_gettime(CLOCK_MONOTONIC, start);
    return elapsed_ns;
}

void set_pcs_high_low(uint8_t pcs_high_low, uint8_t port_index, struct timespec *start) {
    uint64_t elapsed_ns = 0;
    // search devices for matchin pcs
    for (int pcs = 0; pcs < MAX_PCS; pcs++)
    {
        for (int dev = 0; dev < MAX_PCS; dev++)
        {
            if (spi_devices[port_index][dev].device == NULL ||
                spi_devices[port_index][dev].pcs_index != pcs)
            {
                continue;
            }
            // send tick first
            elapsed_ns += get_elapsed_ns(start);
            spi_devices[port_index][dev].spi_tick(spi_devices[port_index][dev].device, elapsed_ns);

            if ((pcs_high_low >> pcs) & 0x1) // pcs is high
            {
                spi_devices[port_index][dev].cs_high(spi_devices[port_index][dev].device);
            }
            else
            {
                spi_devices[port_index][dev].cs_low(spi_devices[port_index][dev].device);
            }
            break;
        }
    }
}

void spi_backend_io(SOCKET client, char *tokens[], int argc) {
    if (argc < 3) {
        send_fmt(client, "ERR usage: spi <port_index> <device_index> ...");
                return;
    }
    char *endptr;
    long port_index = strtol(tokens[1], &endptr, 0);
    if (*endptr != '\0') {
        send_fmt(client, "ERR invalid integer: %s", tokens[1]);
        return;
    }
    if (port_index < 0 || port_index >= SPI_NUM) {
        send_fmt(client, "ERR Invalid SPI port: %d", port_index);
        return;
    }
    long device_index = strtol(tokens[2], &endptr, 0);
    if (*endptr != '\0') {
        send_fmt(client, "ERR invalid integer: %s", tokens[2]);
        return;
    }

    if (device_index < 0 || device_index >= MAX_PCS) {
        send_fmt(client, "ERR Invalid SPI device index: %d", device_index);
        return;
    }

    if (spi_devices[port_index][device_index].device == NULL) {
        send_fmt(client, "ERR No SPI Device at port_index : %d, device index: %d", port_index, device_index);
        return;
    }

    spi_devices[port_index][device_index].backend_io(spi_devices[port_index][device_index].device, 
                                                        client, tokens, argc);
}

#define SPI_UNIX_PATH "/tmp/spi"

/* Thread function signature: Windows vs pthread */
#ifdef _WIN32
DWORD WINAPI spi_loop(LPVOID param)
#else
void* spi_loop(void* param)
#endif
{
    int port_index = *((int *)param);
#ifndef _WIN32
    /* free argument allocated by createSpiThread on Linux */
    free(param);
#endif

    int port = spi_port[port_index];
    SOCKET sock = connect_with_retry("127.0.0.1", port, "SPI", SPI_UNIX_PATH);

    uint8_t status_reg_1 = 0x00;
    uint8_t status_reg_2 = 0x00;
    uint8_t manifacturer_id = 0xef;
    uint8_t mem_type = 0x40;
    uint8_t mem_capacity = 0x17;
    uint8_t dummy = 0x0;
    uint8_t unique_id[8] = {0xa, 0xb, 0xc, 0xd, 0xe, 0xf, 0x0, 0x0};

    // gpio_sock[port_index] = sock;
    printf("[%d] SPI Connected successfully!\n", port);
    unsigned char buffer[10];
    uint8_t data_type = DATA_TYPE_UNKOWN; // unkown
    // run GPIO loop !
    struct timespec start;
    clock_gettime(CLOCK_MONOTONIC, &start);
    while (true)
    {
        int bytes = recv(sock, (char*)buffer, 1, 0);

        if (bytes == 1)
        {
            if (data_type == DATA_TYPE_UNKOWN)
            { // first extract the data type
                data_type = (buffer[0] & 0x03);
                switch (data_type)
                {
                case DATA_TYPE_PCS:
                    data_type = DATA_TYPE_UNKOWN;
                case DATA_TYPE_VALUE:
                    // extract PCS for data
                    set_pcs_high_low((buffer[0] >> 2), port_index, &start); // mask 0b111 = 0x07
                    continue;
                case DATA_TYPE_PCS_SETTING:
                    // extract the values
                    {
                        uint8_t pin_index = (buffer[0] >> 5) & 0x07; // mask 0b111 = 0x07
                        uint8_t ptx = (buffer[0] >> 2) & 0x07;
                        for (int dev = 0; dev < MAX_PCS; dev++)
                        {
                            if (spi_devices[port_index][dev].device == NULL)
                            {
                                continue;
                            }
                            if (spi_devices[port_index][dev].ptx_index == ptx &&
                                spi_devices[port_index][dev].pin_index == pin_index)
                            {
                                uint8_t spi_index = get_spi_index(ptx, pin_index);
                                uint8_t pcs_index = get_pcs_index(ptx, pin_index);
                                // confirm no other device have some conflicting spi and pcs
                                for (int dev2 = 0; dev2 < MAX_PCS; dev2++)
                                {
                                    if (dev2 == dev || spi_devices[port_index][dev2].device == NULL)
                                    {
                                        continue;
                                    }
                                    // assumption
                                    if (spi_devices[port_index][dev2].pcs_index == pcs_index &&
                                        spi_devices[port_index][dev2].spi_index == spi_index)
                                    {
                                        printf("Dev with conflictin spi: %d, pcs: %d", pcs_index, spi_index);
                                        exit(1);
                                    }
                                }
                                // set pcs and spi index
                                spi_devices[port_index][dev].spi_index = spi_index;
                                spi_devices[port_index][dev].pcs_index = pcs_index;
                                printf("set SPI pcs: port: %d, dev: %d, spi_index: %d, pcs_index: %d\n", port_index, dev, spi_index, pcs_index);
                                break;
                            }
                        }
                    }
                    data_type = DATA_TYPE_UNKOWN;
                    continue;
                default: // unkown datatype
                    printf("Unkown spi command: %d\n", data_type);
                    exit(1);
                }
            }

            uint8_t mosi = buffer[0];
           // printf("SPI recv: %d\n", mosi);
            // should access be protected? assumption is device is created before running emulation
            uint64_t elapsed_ns = 0;
            bool result = false;
            for (int dev = 0; dev < MAX_PCS; dev++) {
                if (spi_devices[port_index][dev].device == NULL) {
                    //printf("NULL : port_index: %d, dev: %d", port_index, dev);
                    continue;
                }
                elapsed_ns += get_elapsed_ns(&start);
                spi_devices[port_index][dev].spi_tick(spi_devices[port_index][dev].device, elapsed_ns);

                if (data_type != DATA_TYPE_UNKOWN) {
                    uint8_t miso;
                    result = spi_devices[port_index][dev].spi_io(spi_devices[port_index][dev].device, mosi, &miso);
                    if (result){
                        send(sock, (const char *)&miso, 1, 0);
                        data_type = DATA_TYPE_UNKOWN;
                    // break;
                    }
                }
            }
            if (!result) {
                printf("Failed spi\n");
                exit(1);
            }
        }
        else
        {
            printf("[SPI: %d] error recieved %d bytes!\n", port_index, bytes);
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
int createSpiThread(int portIn)
{
    // TBD handle removal/delete of port?
    for (int i = 0; i < SPI_NUM; i++)
    {
        if (spi_port[i] == portIn)
        {
            printf("SPI Port %d already created!\n", portIn);
            return i;
        }

        if (spi_port[i] == 0)
        {
            // init to nulls
            // for (int j = 0; j < MAX_PINS; j++)
            // {
            //     atomic_store(&gpio_jinst[i][j], NULL);
            // }

            spi_port[i] = portIn;
#ifdef _WIN32
            HANDLE spi_thread = CreateThread(NULL, 0, spi_loop, &i, 0, NULL);
            if (spi_thread == NULL)
            {
                printf("Failed to create spi thread. Error Code: %d\n", GetLastError());
                Sleep(50);
                exit(1);
            }
            printf("Created SPI thread for port: %d!\n", portIn);
#else
            /* allocate arg on heap to avoid &i stack-address bug */
            int *arg = malloc(sizeof(int));
            if (!arg) { perror("malloc"); exit(1); }
            *arg = i;
            pthread_t tid;
            if (pthread_create(&tid, NULL, spi_loop, arg) != 0) {
                perror("Failed to create spi thread");
                free(arg);
                exit(1);
            }
            pthread_detach(tid);
            printf("Created SPI pthread for port: %d!\n", portIn);
#endif
            return i;
        }
    }

    printf("Ran out of SPI ports should not be more than %d\n", SPI_NUM);
    Sleep(50);
    exit(1);
}
