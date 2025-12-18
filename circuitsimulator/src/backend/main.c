#include "backend.h"
#include <pthread.h>
#include "spiflash.h"
#include "eprom.h"

#ifdef IS_PROC
#define MODE_STRING "PROCESS MODE"
#else
#define MODE_STRING "LIBRARY MODE"
#endif

DWORD WINAPI io_loop(LPVOID param);

int main(int argc, char *argv[])
{
    pthread_t thread;
    if (pthread_create(&thread, NULL, io_loop, NULL) != 0) {
        perror("Failed to create io loop thread");
        exit(1);
    }
    
    // Make spi Flash
    const int spi0Index = 1; // 0 based index
    const int spi0PortIndex = createSpiThread(spi0Index);
    sleep(0.1);
    const int spiFlashIndex = spiFlash_registerDevice(spi0PortIndex, w25q128jv_spiflash);
    const int spiFlashPtx = 0;
    const int spiFlashPin = 14;
    spiFlash_pcsPin(spi0PortIndex, spiFlashIndex, spiFlashPtx, spiFlashPin);
    
    // Make EEprom
    const int i2c0index = 1;
    const int i2c0PortIndex = createI2cPort(i2c0index);
    sleep(0.1);
    const int eepromDevIndex = eeprom_Load(i2c0PortIndex);
    
    
    printf("PMM Loaded!\n");
    
    while (true) {
        
    }

    /* Example: parse args */
    if (argc > 1) {
        printf("Arguments:\n");
        for (int i = 0; i < argc; i++) {
            printf("  argv[%d] = %s\n", i, argv[i]);
        }
    }

    /* Call backend init here if needed */
    /* backend_init(); */

    printf("Exiting application\n");
    return 0;
}
