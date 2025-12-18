#include "i2c.h"

// commands
enum {
    TCA6408A_INPUT_PORT,
    TCA6408A_OUTPUT_PORT,
    TCA6408A_POLARITY_INVERSION,
    TCA6408A_CONFIGURATION,
    TCA6408A_INVALID
};

typedef struct
{
    // internal registers
    uint8_t in_prt;
    uint8_t out_prt;
    uint8_t plrty_inv;
    uint8_t config;

    uint8_t cmd;

    uint8_t dev_addr;

    // internal for debug and error guard
    bool send;
    uint8_t xmit_count;
} Tca6408a;