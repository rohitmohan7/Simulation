#include "spi.h"
#include "w25q128jv.h"

enum {
    w25q128jv_spiflash
};

// prototypes
void spiFlash_pcsPin(int portIn, int index, int ptx, int pin);
int spiFlash_registerDevice(int portIn, int flashtype);
