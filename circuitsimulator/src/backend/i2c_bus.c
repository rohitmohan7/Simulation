#include "i2c_bus.h"

void i2c_bus_init(I2c_bus *bus)
{
    bus->i2c_devices = NULL;
    bus->i2c_active_device = NULL;
    bus->capacity = 0;
}

#if 0
int i2c_bus_add_device(I2c_bus *bus, I2c_device dev)
{
    if (bus->size == bus->capacity)
    {
        size_t new_capacity = bus->capacity ? bus->capacity * 2 : 4;
        I2c_device *new_devices = realloc(bus->i2c_devices, new_capacity * sizeof(i2c_device));
        if (!new_devices)
            return -1; // out of memory
        bus->i2c_devices = new_devices;
        bus->capacity = new_capacity;
    }
    //bus->devices[bus->size++] = dev;
    return 0;
}
#endif

uint8_t i2c_bus_get_empty(I2c_bus *bus)
{
    for (int i = 0; i < bus->capacity; i++) {
        if (bus->i2c_devices[i].device == NULL) {
            return i;
        }
    }
    
    // could not find empty create new 
    bus->capacity++;
    I2c_device *new_devices = realloc(bus->i2c_devices, bus->capacity * sizeof(I2c_device));
    if (!new_devices) {
        printf("Count not realloc for new i2c device!\n");
        exit(1); // out of memory
    }
    uint8_t new_index = bus->capacity-1;
    new_devices[new_index].device = NULL;
    // pass the bus
    new_devices[new_index].i2c_bus = bus;
    bus->i2c_devices = new_devices;
    return new_index;
}

void i2c_bus_signal(I2c_bus *bus, uint8_t val)
{
    if (bus->i2c_active_device) {
        bus->i2c_active_device->i2c_signal(bus->i2c_active_device, val);
        return;
    }
    printf("[I2C] error: bus %d recieved signal but no active I2C!\n", bus->index);
    exit(1);
}

void i2c_bus_io(I2c_bus *bus, uint8_t val)
{
    if (bus->i2c_active_device) {
        bus->i2c_active_device->i2c_io(bus->i2c_active_device, val);
    } else { // check for an addr match
        for (int i = 0; i < bus->capacity; i++)
        {
            I2c_device * i2c_device = &bus->i2c_devices[i];
            if (i2c_device->i2c_addr_match(i2c_device, val))
            {
                bus->i2c_active_device = i2c_device;
                break;
            }
        }
    }
}
