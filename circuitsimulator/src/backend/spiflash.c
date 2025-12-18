#include "spiflash.h"
#include <stdio.h>
#include <stdlib.h>

void check_valid_device(jint portIn, jint index) {
    if (portIn < 0 || portIn >= SPI_NUM) {
        fprintf(stderr, "Invalid SPI port: %d\n", portIn);
        exit(1);
    }
    if (index < 0 || index >= MAX_PCS) {
        fprintf(stderr, "Invalid SPI decice index: %d\n", index);
        exit(1);
    }

    if (spi_devices[portIn][index].device == NULL) {
        printf("calling unregister on non registered SPI device\n");
        exit(1);
    }
}

static int get_spi_pin_index(uint8_t ptx, uint8_t pin)
{
    switch (ptx)
    {
    case 0: // PTA
        if (pin == 14)
        {
            return 0;
        }
        else
        {
            printf("Unkown spi pin: %d, ptx index: %d", pin, ptx);
            exit(1);
        }
    case 1: // PTB
        switch (pin)
        {
        case 9: // SPI1_PCS1 (2)
            return 0;
        case 10: // SPI1_PCS0 (2)
            return 1;
        case 20: // SPI2_PCS0(2)
            return 2;
        case 23: // SPI0_PCS5(3)
            return 3;
        default:
            printf("Unkown spi pin: %d, ptx index: %d", pin, ptx);
            exit(1);
        }
    case 2: // PTC
        switch (pin)
        {
        case 0: // SPI0_PCS4 (2)
            return 0;
        case 1: // SPI0_PCS3(2)
            return 1;
        case 2: // SPI0_PCS2(2)
            return 2;
        case 3: // SPI0_PCS1(2)
            return 3;
        case 4: // SPI0_PCS0(2)
            return 4;
        default:
            printf("Unkown spi pin: %d, ptx index: %d", pin, ptx);
            exit(1);
        }
    case 3: // PTD
        switch (pin)
        {
        case 0: // SPI0_PCS0 (2)
            return 0;
        case 4: // SPI0_PCS1(2)
            return 1;
        case 5: // SPI0_PCS2(2)
            return 2;
        case 6: // SPI0_PCS3(2)
            return 3;
        case 11: // SPI2_PCS0(2)
            return 4;
        case 15: // SPI2_PCS1(2)
            return 5;
        default:
            printf("Unkown spi pin: %d, ptx index: %d", pin, ptx);
            exit(1);
        }
    case 4: // PTE
        switch (pin)
        {
        case 0: // UART 1 TX TODO CTS/RTS ? // SPI1_PCS1(2)
            return 0;
        case 4: // SPI1_PCS0(2)
            return 1;
        case 5: // SPI1_PCS2(2)
            return 2;
        case 6: // SPI1_PCS3(2)
            return 3;
        default:
            printf("Unkown spi pin: %d, ptx index: %d", pin, ptx);
            exit(1);
        }
    default:
        printf("Unkown spi pin: %d, ptx index: %d", pin, ptx);
        exit(1);
    }
}

JNIEXPORT int JNICALL Java_SpiFlash_spiPort(JNIEnv *env, jobject obj, jint portIn)
{
    printf("Jni spiPort portIn: %d", portIn);
    return createSpiThread(portIn);
}

int spiFlash_registerDevice(int portIn, int flashtype) {
    if (portIn < 0 || portIn >= SPI_NUM) {
        fprintf(stderr, "Invalid SPI port: %d\n", portIn);
        exit(1);
    }
    for (int index = 0; index < MAX_PCS; index++) {
        if (spi_devices[portIn][index].device == NULL) {
            switch (flashtype) {
                case w25q128jv_spiflash:
                    spi_devices[portIn][index].device = malloc(sizeof(w25q_t));
                    spi_devices[portIn][index].ptx_index = 0xFF;
                    spi_devices[portIn][index].pin_index = 0xFF;
                    w25q_init(spi_devices[portIn][index].device);
                    spi_devices[portIn][index].cs_low = w25q_cs_low;
                    spi_devices[portIn][index].cs_high = w25q_cs_high;
                    spi_devices[portIn][index].spi_io = w25q_io;
                    spi_devices[portIn][index].spi_tick = w25q_tick;
                    spi_devices[portIn][index].backend_io = w25q_backend_io;
                    break;
                default:
                    printf("inrecognized spi flash type!\n");
                    exit(1);
            }
            if (spi_devices[portIn][index].device == NULL) {
                perror("malloc failed");
                exit(1);
            }
            //spi_mutex_init(&spi_devices[portIn][index].lock);
            return index;
        }
    }
    /* No free slot found */
    printf("SPI no free slot for bus index: %d!\n", portIn);
    exit(1);
}

JNIEXPORT int JNICALL Java_SpiFlash_registerDevice(JNIEnv *env, jobject obj, jint portIn, jint flashtype)
{
    printf("Jni SpiFlash registerDevice portIn: %d, flashtype: %d", portIn, flashtype);
    return spiFlash_registerDevice(portIn, flashtype);
}

JNIEXPORT void JNICALL Java_SpiFlash_unregisterDevice(JNIEnv *env, jobject obj, jint portIn, jint index)
{
    printf("Jni unregisterDevice portIn: %d, index: %d", portIn, index);
    check_valid_device(portIn, index);
    free(spi_devices[portIn][index].device);
    spi_devices[portIn][index].device = NULL;
}

JNIEXPORT void JNICALL Java_SpiFlash_csHigh(JNIEnv *env, jobject obj, jint portIn, jint index)
{
    printf("Jni csHigh portIn: %d, index: %d", portIn, index);
    check_valid_device(portIn, index);
    spi_devices[portIn][index].cs_high(spi_devices[portIn][index].device);
}

JNIEXPORT void JNICALL Java_SpiFlash_csLow(JNIEnv *env, jobject obj, jint portIn, jint index)
{
    printf("Jni csLow portIn: %d, index: %d", portIn, index);
    check_valid_device(portIn, index);
    spi_devices[portIn][index].cs_low(spi_devices[portIn][index].device);
}

void spiFlash_pcsPin(int portIn, int index, int ptx, int pin) {
    check_valid_device(portIn, index);

    if (ptx < 0 || ptx > 4 || pin < 0 || pin > 31) // allow to reset the pcs
    {
        spi_devices[portIn][index].ptx_index = 0xFF;
        spi_devices[portIn][index].pin_index = 0xFF;
        return;
    }

    uint8_t spi_pin_index = get_spi_pin_index(ptx, pin);
    
    // make sure no other
    for (int dev = 0; dev < MAX_PCS; dev++)
    {
        if (dev == index) { // let own dev reset it
            continue;
        }

        if (spi_devices[portIn][dev].device == NULL)
        {
            continue;
        }

        if (spi_pin_index == spi_devices[portIn][dev].pin_index && spi_devices[portIn][dev].ptx_index == ptx)
        {
            printf("SPI Device port : %d, index: %d already has PTX pin configured as PCS!\n", ptx, dev);
            exit(1);
        }
    }
    
    //printf("Setting ptx_index %d ping_index %d for port_index %d dev index %d", ptx, spi_pin_index, portIn, index);
    spi_devices[portIn][index].ptx_index = ptx;
    spi_devices[portIn][index].pin_index = spi_pin_index;
}

JNIEXPORT void JNICALL Java_SpiFlash_pcsPin(JNIEnv *env, jobject obj, jint portIn, jint index, jint ptx, jint pin)
{
    printf("Jni pcsPin portIn: %d, index: %d, ptx: %d, pin: %d", portIn, index, ptx, pin);
    spiFlash_pcsPin(portIn, index, ptx, pin);
}
