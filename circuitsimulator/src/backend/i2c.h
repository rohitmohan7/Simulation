#include "i2c_bus.h"

#define I2C_NUM 2

// addr helpers
#define I2C_A1_AD_MASK (0xFEU)
#define I2C_A1_AD_SHIFT (1U)
#define I2C_A1_GET_AD(val) (((val) & I2C_A1_AD_MASK) >> I2C_A1_AD_SHIFT)

extern int i2c_port[I2C_NUM];

extern I2c_bus i2c_buses[I2C_NUM];
extern SOCKET i2c_serial_sock[I2C_NUM];

int createI2cPort(int portIn);
void send_signal_to_serial(uint8_t value, I2c_bus * i2c_bus);
void send_to_serial(uint8_t value, I2c_bus *i2c_bus);

enum
{
    I2C_STOP = 1,
    I2C_REPEATED_START,
    I2C_ACK,
    I2C_NACK
};
