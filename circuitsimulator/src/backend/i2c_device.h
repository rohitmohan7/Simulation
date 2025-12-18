
#include "backend.h"
typedef struct I2c_bus I2c_bus;

typedef struct I2c_device
{
    uint8_t addr; // should address be a changeable field during simulation ?
    void *device;
    struct I2c_bus *i2c_bus;
    bool (*i2c_addr_match)(struct I2c_device *, uint8_t);
    void (*i2c_io)(struct I2c_device *, uint8_t);
    void (*i2c_signal)(struct I2c_device *, uint8_t);
    void (*backend_io)(struct I2c_device *, SOCKET client, char *tokens[], int argc);
#ifndef IS_PROC
    jobject jinstance;
#endif
} I2c_device;

I2c_device *get_i2c_device(uint8_t bus_index, uint8_t dev_index);
void del_i2c_device(JNIEnv *env, uint8_t bus_index, uint8_t dev_index);
