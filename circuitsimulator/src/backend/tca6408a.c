#include "tca6408a.h"

void tca6408a_init(I2c_device *i2c_device)
{
    Tca6408a *tca6408a = (Tca6408a *)i2c_device->device;

    tca6408a->cmd = TCA6408A_INVALID;

    /* set internal registers */
    tca6408a->in_prt = 0x0;
    tca6408a->out_prt = 0xff;
    tca6408a->plrty_inv = 0x0;
    tca6408a->config = 0xff;

    // init logic levels 0 (ADDR LOW)
    tca6408a->dev_addr = 0x20;

    tca6408a->send = false;
    tca6408a->xmit_count = 0;
}

bool tca6408a_addr_match(I2c_device *i2c_device, uint8_t val)
{
    Tca6408a *tca6408a = i2c_device->device;
    if (tca6408a->xmit_count != 0) {
        printf("tca6408a_addr_match invalid xmit count! : %d\n", tca6408a->xmit_count);
        exit(1);
    }

    if (tca6408a->dev_addr == I2C_A1_GET_AD(val)) // START + ADDR
    {
        tca6408a->xmit_count++;
        tca6408a->send = (val & 1)? true: false;
        // send an ack
        send_signal_to_serial(I2C_ACK, i2c_device->i2c_bus);

        if (tca6408a->send)
        {   // send reg byte
            switch (tca6408a->cmd) {
                case TCA6408A_INPUT_PORT:
                    send_to_serial(tca6408a->in_prt, i2c_device->i2c_bus);
                    break;
                case TCA6408A_OUTPUT_PORT:
                    send_to_serial(tca6408a->out_prt, i2c_device->i2c_bus);
                    break;
                case TCA6408A_POLARITY_INVERSION:
                    send_to_serial(tca6408a->plrty_inv, i2c_device->i2c_bus);
                    break;
                case TCA6408A_CONFIGURATION:
                    send_to_serial(tca6408a->config, i2c_device->i2c_bus);
                    break;
                default:
                    printf("ERR tca6408a received invalid read CMD!\n");
                    exit(1);
            }
        }
        return true;
    }
    return false;
}

void tca6408a_io(I2c_device *i2c_device, uint8_t val)
{
    Tca6408a *tca6408a = i2c_device->device;
    if (tca6408a->send)
    { // should never get here but just incase
        printf("ERR Tca6408a in send mode when recieved IO data!\n");
        exit(1);
    }

    switch (tca6408a->xmit_count) {
        case 1: // CMD
            tca6408a->cmd = val;
            break;
        case 2: //data
             switch (tca6408a->cmd) {
                case TCA6408A_INPUT_PORT:
                    printf("WARN tca6408a write to INPUT_PORT has no effect!\n");
                    exit(1); // exit for debug purposes for now..
                    //tca6408a->in_prt = val;
                    break;
                case TCA6408A_OUTPUT_PORT:
                    tca6408a->out_prt = val;
                    break;
                case TCA6408A_POLARITY_INVERSION:
                    tca6408a->plrty_inv = val;
                    break;
                case TCA6408A_CONFIGURATION:
                    tca6408a->config = val;
                    break;
                default:
                    printf("ERR tca6408a received invalid write CMD : %d\n", tca6408a->cmd);
                    exit(1);
            }
            break;
        default:
            printf("ERR Tca6408a I/O invalid xmit count: %d\n", tca6408a->xmit_count);
            exit(1);
    }
    tca6408a->xmit_count++;
    // send an ack
    send_signal_to_serial(I2C_ACK, i2c_device->i2c_bus);
}

void tca6408a_signal(I2c_device *i2c_device, uint8_t val) {
    printf("tca6408a_io signal!\n");
    Tca6408a *tca6408a = i2c_device->device;

    if (tca6408a->xmit_count == 0) {
        printf("tca6408a ERR recv I2C signal when xmit 0!\n");
        exit(1);
    }

    switch (val)
    {
    case I2C_STOP: /* TBD Group cmd */
    case I2C_REPEATED_START:
        if (val == I2C_STOP)
        { // for stop clear cmd
            tca6408a->cmd = TCA6408A_INVALID;
        } else {
            printf("tca6408a_io r start!\n");
        }
        tca6408a->xmit_count = 0;
        tca6408a->send = false;
        i2c_device->i2c_bus->i2c_active_device = NULL; // let it readdress!
                                                     // currEfuse->xmit_count = 0; for stop?
        break;
    case I2C_ACK:
        printf("tca6408a RECIEVED ACK!\n");
        exit(1);
        break;
    case I2C_NACK: // after master NACK on last byte should come stop
        if (!tca6408a->send)
        {
            printf("tca6408a RECIEVED NACK WHILE RECIEVING!\n");
            exit(1);
        }
        // CHECK?
        // tca6408a->send = false;
        //tca6408a->xmit_count = 0;
        break;
    default:
        printf("[I2C] tca6408a error: Unkown Signal!!!\n");
        exit(1);
    }
}

void tca6408a_backend_io(I2c_device *i2c_device, SOCKET client, char *tokens[], int argc)
{
    send_fmt(client, "ERR usage: tca6408a NOT SUPPORTED!");
}

// javac
JNIEXPORT int JNICALL Java_Tca6408a_i2cPort(JNIEnv *env, jobject obj, jint portIn)
{
    return createI2cPort(portIn);
}

/* Expectation is emulator is only started after CBs created ! no mutex!!*/
JNIEXPORT jint JNICALL Java_Tca6408a_loadDevice(JNIEnv *env, jobject thisObj, jint port_index)
{
    if (port_index < 0 || port_index >= I2C_NUM)
    {
        fprintf(stderr, "Invalid I2C port: %d\n", port_index);
        exit(1);
    }

    // get an empty index from the bus
    uint8_t index = i2c_bus_get_empty(&i2c_buses[port_index]);
    I2c_device * i2c_device = &i2c_buses[port_index].i2c_devices[index];
    i2c_device->device = malloc(sizeof(Tca6408a));
    i2c_device->i2c_io = tca6408a_io;
    i2c_device->i2c_addr_match = tca6408a_addr_match;
    i2c_device->i2c_signal = tca6408a_signal;
    i2c_device->backend_io = tca6408a_backend_io;

#ifndef IS_PROC
    // need for sending out values
    if (!jvm)
    {
        (*env)->GetJavaVM(env, &jvm);
    }

    i2c_device->jinstance = (*env)->NewGlobalRef(env, thisObj);
#endif
    tca6408a_init(i2c_device);
    printf("Loaded IO Expander!, bus index: %d, index: %d\n", port_index, index);
    return index;
}

// JNI del has problem if not deleted in order of creating!
JNIEXPORT void JNICALL Java_Tca6408a_delDevice(JNIEnv *env, jobject obj, jint port_index, jint index)
{
    del_i2c_device(env, port_index, index);
}

// JNI del has problem if not deleted in order of creating!
JNIEXPORT void JNICALL Java_Tca6408a_updatePortIn(JNIEnv *env, jobject obj, jint port_index, jint index, jint val)
{
    I2c_device *i2c_device = get_i2c_device(port_index, index);
    Tca6408a *tca6408a = (Tca6408a *)i2c_device->device;
    tca6408a->in_prt = val;
  //  printf("updated Tca6408a bus %d index: %d, pin status: 0x%x\n", port_index, index, tca6408a->in_prt);
}

// JNI del has problem if not deleted in order of creating!
JNIEXPORT void JNICALL Java_Tca6408a_updateAddr(JNIEnv *env, jobject obj, jint port_index, jint index, jboolean addr)
{
    I2c_device *i2c_device = get_i2c_device(port_index, index);
    Tca6408a *tca6408a = (Tca6408a *)i2c_device->device;
    if (addr == JNI_TRUE) { // ADDR high
        tca6408a->dev_addr = 0x21;
    } else {
        tca6408a->dev_addr = 0x20;
    }
    printf("updated Tca6408a bus %d index: %d, addr: 0x%x\n", port_index, index, tca6408a->dev_addr);
}
