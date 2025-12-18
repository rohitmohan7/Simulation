#include "i2c.h"

I2c_device *get_i2c_device(uint8_t bus_index, uint8_t dev_index)
{
    if (bus_index < 0 || bus_index >= I2C_NUM)
    {
        fprintf(stderr, "Invalid I2C bus index: %d\n", bus_index);
        exit(1);
    }
    if (dev_index < 0 || dev_index >= i2c_buses[bus_index].capacity)
    {
        printf("Invalid I2C device index: %d\n", dev_index);
        exit(1);
    }
    I2c_device *i2c_device = &i2c_buses[bus_index].i2c_devices[dev_index];
    if (i2c_device->device == NULL)
    {

        printf("Del called on empty device!!!\n");
        exit(1);
    }
    return i2c_device;
}

void del_i2c_device(JNIEnv *env, uint8_t bus_index, uint8_t dev_index)
{
    I2c_device *i2c_device = get_i2c_device(bus_index, dev_index);

#ifndef IS_PROC
    if (i2c_device->jinstance)
    {
        (*env)->DeleteGlobalRef(env, i2c_device->jinstance);
        i2c_device->jinstance = NULL;
    }
    else
    {
        printf("Java object for bus %d, device_index %d, does not exists!\n", bus_index, dev_index);
        //exit(1);
    }
#endif
    free(i2c_device->device);
    i2c_device->device = NULL;
    printf("removed I2C device index: %d, bus index: %d\n", dev_index, bus_index);
}
