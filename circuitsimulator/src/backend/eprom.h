#include "i2c.h"

#define EPROM_PAGE_SIZE 32
#define EPROM_SIZE 8192
typedef struct
{
    uint8_t port_index;
    uint8_t dev_addr;
    // uint8_t control;
    uint16_t mem_addr;
    uint8_t write_page[EPROM_PAGE_SIZE];
    int write_index;
    int read_index;
    uint8_t mem[EPROM_SIZE];
    bool send;
} Eprom;


int eeprom_Load(int port_index);
