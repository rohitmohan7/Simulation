#include "backend.h"
#define GPIO_NUM 5
/* GPIO SECTION */
static _Atomic int gpio_port[GPIO_NUM] = {0, 0, 0, 0, 0};                                                           // written to by createGpioThread should be only read by other
static _Atomic SOCKET gpio_sock[GPIO_NUM] = {SOCKET_ERROR, SOCKET_ERROR, SOCKET_ERROR, SOCKET_ERROR, SOCKET_ERROR}; // written to by gpio_loop should be only read by other

enum
{
    GPIO_PULL_ENABLE,
    GPIO_PULL_DISABLE,
    GPIO_VALUE,
};

enum
{
    JAVA_PULL_UP,
    JAVA_PULL_DOWN,
    JAVA_PULL_DISABLE,
};
#define MAX_PINS 32
static _Atomic jobject gpio_jinst[GPIO_NUM][MAX_PINS];

static uint32_t arincOut = 0;
static uint8_t arincIndex = 0;
