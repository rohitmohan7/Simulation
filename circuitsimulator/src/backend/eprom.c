#include "eprom.h"

bool eeprom_addr_match(I2c_device *i2c_device, uint8_t val)
{
    Eprom *eeprom = i2c_device->device;
    if (eeprom->dev_addr == I2C_A1_GET_AD(val)) // START + ADDR
    {
        if (val & 1)
        {
            eeprom->send = true; // tx
        }
        else
        {
            eeprom->write_index = 0; // init write index
            eeprom->send = false;      // slave recv
        }
        // send an ack
        send_signal_to_serial(I2C_ACK, i2c_device->i2c_bus);

        if (eeprom->send)
        {   // send membyte
            //  printf("Eprim Addr send! : 0x%x\n", eprom.mem[eprom.mem_addr]);
            uint8_t byte_to_send = eeprom->mem[eeprom->mem_addr];
            eeprom->mem_addr++;
            if (eeprom->mem_addr >= EPROM_SIZE) // roll over
            {
                eeprom->mem_addr = 0;
            }
            eeprom->read_index = 0;
            //  printf("s: %d\n", byte_to_send);
            send_to_serial(byte_to_send, i2c_device->i2c_bus);
        }
        return true;
    }
    return false;
}

void eeprom_io(I2c_device *i2c_device, uint8_t val)
{
    Eprom *eeprom = i2c_device->device;
    if (eeprom->write_index > -1)
    { // write op
      // printf("eprom.write_index > -1!: %d\n", /*eprom.write_index*/ val);
        if (eeprom->send)
        { // should never get here but just incase
            printf("EPROM in send when write_index > -1");
            exit(1);
        }

        switch (eeprom->write_index)
        {
        case 0: // high Addr
                //                printf ("eprom low addr: %d\n", val);
            eeprom->mem_addr = (eeprom->mem_addr & 0x00FF) | ((uint16_t)(val & 0xF8) << 8);
           // eeprom->mem_addr = (eeprom->mem_addr & 0xFF00) | val;
            eeprom->write_index++;
            break;
        case 1:
            eeprom->mem_addr = (eeprom->mem_addr & 0xFF00) | val;
           // eeprom->mem_addr = (eeprom->mem_addr & 0x00FF) | ((uint16_t)(val & 0xF8) << 8);

            if (eeprom->mem_addr >= EPROM_SIZE)
            {
                printf("Eprom Op Addr Violation!: %d\n", eeprom->mem_addr);
                exit(1);
            }

            uint16_t page_start_addr = eeprom->mem_addr & ~(EPROM_PAGE_SIZE - 1);
            // load into internal page buffer
            memcpy(eeprom->write_page, &eeprom->write_page[page_start_addr], EPROM_PAGE_SIZE);
            eeprom->write_index++;
            //                printf("eprom high addr: %d, idx: %d\n", val, eprom.write_index);
            break;
        default:
            uint8_t page_offset = eeprom->mem_addr % EPROM_PAGE_SIZE;
            eeprom->write_page[page_offset] = val;
            // Increment only the lower 5 bits of mem_addr (i.e., page offset) with wraparound
            eeprom->mem_addr = (eeprom->mem_addr & ~(EPROM_PAGE_SIZE - 1)) | ((page_offset + 1) % EPROM_PAGE_SIZE);
            eeprom->write_index++;
            break;
        }
        // send an ack
        send_signal_to_serial(I2C_ACK, i2c_device->i2c_bus);
    } else {
        printf("Eeprom wrinte index is <0!\n");
        exit(1);
    }
}

void eeprom_signal(I2c_device *i2c_device, uint8_t val)
{
    Eprom *eeprom = i2c_device->device;
    switch (val)
    {
    case I2C_STOP:
        //            printf("EEPROM I2C STOP!\n");
        if (eeprom->write_index > -1)
        {
            if (!eeprom->send && eeprom->write_index > 2) // additional checks just to make sure no issues with I2C
            {
                uint16_t page_start_addr = eeprom->mem_addr & ~(EPROM_PAGE_SIZE - 1);

                // Optional: Bounds check
                if (page_start_addr + EPROM_PAGE_SIZE <= EPROM_SIZE)
                {
#if 0
                        printf("Writing to index : %x", page_start_addr);
                        for (int i = 0; i < EPROM_PAGE_SIZE; i++) {
                            printf("%x, ", eeprom->write_page[i]);
                        }
                        printf("\n");
#endif
                    // printf("eprom write index on write: %d\n", eeprom->write_index);
                    memcpy(&eeprom->mem[page_start_addr], eeprom->write_page, EPROM_PAGE_SIZE);
                }
                else
                {
                    printf("EEPROM MEM WRITE OUT OF BOUNDS!\n");
                    // Handle error: out-of-bounds write attempt
                    exit(1);
                }
            }
            else
            {
                printf("EEPROM invalid STOP, send: %d, write index: %d\n", eeprom->send, eeprom->write_index);
                exit(1);
            }
            eeprom->write_index = -1;
        }
        else if (eeprom->send)
        { // actively sending
            eeprom->send = false;
            // eeprom->read_index = -1;
        }
        i2c_device->i2c_bus->i2c_active_device = NULL;
        break;
    case I2C_REPEATED_START:
        if (eeprom->write_index > -1)
        {
            if (!eeprom->send && eeprom->write_index == 2)
            {
                eeprom->write_index = -1;
                i2c_device->i2c_bus->i2c_active_device = NULL;
                // just and addr write for reading
            }
            else
            {
                printf("EEPROM invalid RSTART, send: %d, write index: %d\n", eeprom->send, eeprom->write_index);
                exit(1);
            }
        }
        else if (eeprom->send)
        {
            printf("EEPROM invalid RSTART while sending, write index: %d\n", eeprom->write_index);
            exit(1);
        }
        break;
    case I2C_ACK: // what about FACK ??
        if (eeprom->send && eeprom->read_index >= 0)
        {
            uint8_t byte_to_send = eeprom->mem[eeprom->mem_addr];
            eeprom->mem_addr++;
            if (eeprom->mem_addr >= EPROM_SIZE) // roll over
            {
                eeprom->mem_addr = 0;
            }

            send_to_serial(byte_to_send, i2c_device->i2c_bus);
            eeprom->read_index++;
        }
        else
        {
            printf("recieved EROM AK when not in send %d or invalid read index! %d:\n", eeprom->send, eeprom->read_index);
            exit(1);
        }
        break;
    case I2C_NACK:
        if (!eeprom->send)
        {
            printf("recieved EROM NAK when not in send!\n");
            exit(1);
        }
        break;
    default:
        break;
    }
}

void eeprom_init(I2c_device *i2c_device) {
    Eprom *eeprom = i2c_device->device;
       // iniit eeprom
    eeprom->dev_addr = 0x50; // test addr
    eeprom->write_index = -1;
    eeprom->read_index = -1;
    eeprom->mem_addr = 0;
}

void eeprom_backend_io(I2c_device *i2c_device, SOCKET client, char *tokens[], int argc)
{
    if (argc < 4)
    {
        send_fmt(client, "ERR usage: i2c <bus_index> <device_index> <command> ...");
        return;
    }

    char *endptr;
    long addr;
    Eprom *eeprom = i2c_device->device;

    if (strcmp(tokens[3], "dump") == 0)
    {
        if (argc < 7)
        {
            send_fmt(client, "ERR usage: i2c <bus_index> <device_index> dump <addr> <size> <filepath>");
            return;
        }

        addr = strtol(tokens[4], &endptr, 0);
        if (*endptr != '\0' || addr < 0 || addr >= EPROM_SIZE)
        {
            send_fmt(client, "ERR invalid addr: %s (max 0x%lx)", tokens[4], (long)EPROM_SIZE - 1);
            return;
        }

        long size = strtol(tokens[5], &endptr, 0);
        if (*endptr != '\0' || size < 1 || addr > EPROM_SIZE - size)
        {
            send_fmt(client, "ERR invalid size or addr+size out of range: addr=0x%lx, size=%ld, max=0x%lx",
                     addr, size, (long)EPROM_SIZE);
            return;
        }

        const char *filepath = tokens[6];
        FILE *fp = fopen(filepath, "wb");
        if (!fp)
        {
            send_fmt(client, "ERR failed to open file for writing: %s", filepath);
            return;
        }

        size_t written = fwrite(eeprom->mem + addr, 1, (size_t)size, fp);
        fclose(fp);

        if (written != (size_t)size)
        {
            send_fmt(client, "ERR failed to write full dump, wrote %zu/%ld bytes", written, size);
            return;
        }

        send_fmt(client, "OK Eeprom dumped %ld bytes from 0x%lx to %s", size, addr, filepath);
    }
    else if (strcmp(tokens[3], "read") == 0)
    {
        if (argc < 6)
        {
            send_fmt(client, "ERR usage: i2c <bus_index> <device_index> read <addr> <filepath>");
            return;
        }

        addr = strtol(tokens[4], &endptr, 0);
        if (*endptr != '\0' || addr < 0 || addr >= EPROM_SIZE)
        {
            send_fmt(client, "ERR invalid addr: %s (max 0x%lx)", tokens[4], (long)EPROM_SIZE - 1);
            return;
        }

        const char *filepath = tokens[5];
        FILE *fp = fopen(filepath, "rb");
        if (!fp)
        {
            send_fmt(client, "ERR failed to open file for reading: %s", filepath);
            return;
        }

        // Calculate maximum bytes we can read into memory
        size_t max_size = EPROM_SIZE - addr;
        size_t bytes_read = fread(eeprom->mem + addr, 1, max_size, fp);
        fclose(fp);

        if (bytes_read == max_size && !feof(fp))
        {
            send_fmt(client, "ERR file too large to fit in memory: max %zu bytes at 0x%lx", max_size, addr);
            return;
        }

        send_fmt(client, "OK Eeprom loaded %zu bytes from %s to 0x%lx", bytes_read, filepath, addr);
    }
    else if (strcmp(tokens[3], "reset") == 0)
    {
        // reset the eeprom mem
        memset(eeprom->mem, 0xFF, EPROM_SIZE);
        send_fmt(client, "OK Eeprom mem reset!");
    }
    else
    {
        send_fmt(client, "ERR unrecognized command for w25 SPI flash!");
    }
}

int eeprom_Load(int port_index) {
    if (port_index < 0 || port_index >= I2C_NUM)
    {
        fprintf(stderr, "Invalid I2C port: %d\n", port_index);
        exit(1);
    }

    // get an empty index from the bus
    uint8_t index = i2c_bus_get_empty(&i2c_buses[port_index]);
    I2c_device *i2c_device = &i2c_buses[port_index].i2c_devices[index];
    i2c_device->device = malloc(sizeof(Eprom));
    i2c_device->backend_io = eeprom_backend_io;
    i2c_device->i2c_io = eeprom_io;
    i2c_device->i2c_addr_match = eeprom_addr_match;
    i2c_device->i2c_signal = eeprom_signal;

    eeprom_init(i2c_device);
    printf("Loaded eprom! bus index: %d, index: %d\n", port_index, index);
    return index;
}

/* Expectation is emulator is only started after CBs created ! no mutex!!*/
JNIEXPORT jint JNICALL Java_Eeprom_load(JNIEnv *env, jobject thisObj, jint port_index)
{
    printf("jni eeprom load port_index: %d", port_index);

    // get an empty index from the bus
    uint8_t index = eeprom_Load(port_index);
    
#ifndef IS_PROC
    I2c_device *i2c_device = &i2c_buses[port_index].i2c_devices[index];
    i2c_device->jinstance = NULL;

    if (!jvm)
    {
        (*env)->GetJavaVM(env, &jvm);
    }
#endif
    return index;
}

// JNI del has problem if not deleted in order of creating!
JNIEXPORT void JNICALL Java_Eeprom_del(JNIEnv *env, jobject obj, jint port_index, jint index)
{
    printf("jni eeprom del port_index: %d, index: %d", port_index, index);
    del_i2c_device(env, port_index, index);
}

JNIEXPORT int JNICALL Java_Eeprom_i2cPort(JNIEnv *env, jobject obj, jint portIn)
{
    printf("jni eeprom i2cport portIn: %d", portIn);
    return createI2cPort(portIn);
}

JNIEXPORT void JNICALL Java_Eeprom_setAddr(JNIEnv *env, jobject obj, jint port_index, jint index, jint addr)
{
    printf("jni eeprom setAddr portIn: %d, index: %d, addr: 0x%x", port_index, index, addr);
    I2c_device *i2c_device = get_i2c_device(port_index, index);
    Eprom *eeprom = (Eprom *)i2c_device->device;
    eeprom->dev_addr = addr;
   // printf("updated Eeprom bus index: %d, dev index: %d, addr: 0x%x\n", port_index, index, addr);
}
