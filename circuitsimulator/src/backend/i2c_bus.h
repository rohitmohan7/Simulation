#include "i2c_device.h"

typedef struct I2c_bus
{
    I2c_device * i2c_devices;
    size_t size;     // number of devices currently in use
    size_t capacity; // allocated capacity

    I2c_device * i2c_active_device;
    uint8_t index;
    JNIEnv *env;
} I2c_bus;

uint8_t i2c_bus_get_empty(I2c_bus *bus);
void i2c_bus_signal(I2c_bus *bus, uint8_t val);
void i2c_bus_io(I2c_bus *bus, uint8_t val);
void i2c_bus_init(I2c_bus *bus);
