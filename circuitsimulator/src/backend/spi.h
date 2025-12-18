#include "backend.h"
#include "spi_mutex.h"

#ifndef SPI_
#define SPI_
#define SPI_NUM 2
#define MAX_PCS 6 // max spi devices
static int spi_port[SPI_NUM] = {0, 0}; // written to by createGpioThread should be only read by other
//static _Atomic jobject spi_jinst[SPI_NUM][MAX_PCS];
typedef struct spi_device {
    //_Atomic(void *) device;
    void * device;
    uint8_t ptx_index;
    uint8_t pin_index;
    uint8_t pcs_index;
    uint8_t spi_index;
    
    //spi_mutex_t lock;  // protects chip state
    void (*cs_low)(void *);
    void (*cs_high)(void *);
    bool (*spi_io)(void *, uint8_t, uint8_t*);
    void (*spi_tick)(void *, uint64_t);
    void (*backend_io) (void *, SOCKET client, char *tokens[], int argc);
   // bool (*pcs_setting)(void *f_v, uint8_t mosi, uint8_t *miso);
} spi_device;

//static spi_device spi_devices[SPI_NUM][MAX_PCS] = {0};
extern spi_device spi_devices[SPI_NUM][MAX_PCS];

int createSpiThread(int portIn);
#endif
