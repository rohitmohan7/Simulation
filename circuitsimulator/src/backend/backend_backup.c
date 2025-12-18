#include "backend.h"

#define I2C_NUM 2
_Atomic int i2c_port[I2C_NUM] = {0, 0};
static _Atomic SOCKET i2c_serial_sock[I2C_NUM] = {SOCKET_ERROR, SOCKET_ERROR};
//static CRITICAL_SECTION cs[I2C_NUM];

#define TEST_ADDR 0x7EU

// commands 
#define READ_VIN 0x88
#define READ_VOUT 0x8B
#define READ_IIN 0x89
#define OPERATION 0x01
//#define FACK_ENABLE

#define PEC_BYTE
//#define I2C_DEBUG

enum
{
    I2C_STOP = 1,
    I2C_REPEATED_START,
    I2C_ACK,
    I2C_NACK
};

enum {
    READ_WRITE_BYTE,
    READ_BYTE,
    SEND_BYTE,
    READ_WORD,
    READ_WRITE_WORD
    // TBD Block read
};

unsigned int cmd_type (unsigned int cmd) {
    switch (cmd) {
    case READ_VIN:
    case READ_VOUT:
    case READ_IIN:
        return READ_WORD;
    case OPERATION:
        return READ_WRITE_BYTE;
    default:
        printf("INVALID CMD: %d\n", cmd);
    }
    return 0;
}

// Define the Efuse struct
struct Efuse {
    // Add members to this struct as necessary
    _Atomic uint8_t addr; // Example member, modify as needed
    _Atomic bool recv;
    _Atomic uint8_t command_id;
    _Atomic uint8_t xmit_count;
    _Atomic uint8_t index;
    
    uint8_t crc;
    
    // values
    _Atomic uint16_t Vin;
    _Atomic uint16_t Vout;
    _Atomic uint16_t VinCurr;
    
    // 8 bit values
    _Atomic uint8_t op;

    _Atomic uint8_t recv_op;

    // maybe we pass as a struct ?
    _Atomic double VinJava;
    _Atomic double VoutJava;
    _Atomic double VinCurrJava;
    _Atomic bool empty;
};


#define MAX_EFUSE 25  // Up to 25 addresses for single I2C line

// Declare variables
static struct Efuse efuses[I2C_NUM][MAX_EFUSE];            // Array of Efuse structs
static struct Efuse *currEfuse[I2C_NUM] = { NULL, NULL };  // Pointer to current Efus

void crc8_smbus(uint8_t data, uint8_t port_index)
{
    uint8_t poly = 0x07; // x^8 + x^2 + x + 1

    currEfuse[port_index]->crc ^= data;
    for (uint8_t bit = 0; bit < 8; bit++)
    {
        if (currEfuse[port_index]->crc & 0x80)
        {
            currEfuse[port_index]->crc = ((currEfuse[port_index]->crc << 1) ^ poly) & 0xFF;
        }
        else
        {
            currEfuse[port_index]->crc = (currEfuse[port_index]->crc << 1) & 0xFF;
        }
    }
   // printf("CRC: %d, dat: %d\n", currEfuse->crc, data);
    //return crc;
}

//static SOCKET serial_sock;

unsigned int get_m(uint8_t port_index) {
    switch (currEfuse[port_index]->command_id)
    {
    case READ_VIN:
    case READ_VOUT:
        return 1166;
    default:
        return 0;
    }
}

int get_b(uint8_t port_index)
{
    switch (currEfuse[port_index]->command_id)
    {
    case READ_VIN:
    case READ_VOUT:
        return 0;
    default:
        return 0;
    }
}

int get_R(uint8_t port_index)
{
    switch (currEfuse[port_index]->command_id)
    {
    case READ_VIN:
    case READ_VOUT:
        return -2;
    default:
        return 0;
    }
}

uint16_t getRegVal(bool update, uint8_t port_index) {

    switch (currEfuse[port_index]->command_id)
    {
    case READ_VIN:
        if (update) {
            int m = get_m(port_index);
            int b = get_b(port_index);
            int R = get_R(port_index);
            uint16_t fY = ((m * currEfuse[port_index]->VinJava) + b) * pow(10, R);
            // send computed value
            currEfuse[port_index]->Vin = fY; // prevent inadvert update!
        }
        return currEfuse[port_index]->Vin;
    case READ_VOUT:
        if (update)
        {
            int m = get_m(port_index);
            int b = get_b(port_index);
            int R = get_R(port_index);
            uint16_t fY = ((m * currEfuse[port_index]->VoutJava) + b) * pow(10, R);
            // send computed value
            currEfuse[port_index]->Vout = fY; // prevent inadvert update!
        }
        return currEfuse[port_index]->Vout;
    case READ_IIN:
        if (update)
        {
            // formula missing for IIN?
            //uint16_t fY = ((m * currEfuse->VinCurrJava) + b) * pow(10, R);
            // send computed value
           // currEfuse->VinCurr = fY; // prevent inadvert update!

            currEfuse[port_index]->VinCurr = (int)round(currEfuse[port_index]->VinCurrJava);
            //printf("Sending %d, port: %d \n", currEfuse[port_index]->VinCurr, port_index);
        }
        return currEfuse[port_index]->VinCurr;
    default:
        return 0;
    }
}

uint16_t getRegByteVal(uint8_t port_index) {
    switch (currEfuse[port_index]->command_id)
    {
    case OPERATION:
        return currEfuse[port_index]->op;
    }
    return 0;
}

void setRegByteVal(uint8_t val, uint8_t port_index) {
    switch (currEfuse[port_index]->command_id)
    {
    case OPERATION:
#ifdef PEC_BYTE
        currEfuse[port_index]->recv_op = val;
#else
        currEfuse[port_index]->op = val;
#endif
        return;
    }
    //return 0;
}

uint8_t getLowByte(uint8_t port_index)
{
    return (uint8_t)(getRegVal(true, port_index) & 0x00FF);
}

uint8_t getHighByte(uint8_t port_index)
{
    return (uint8_t)(getRegVal(false, port_index) >> 8);
}

#pragma comment(lib, "ws2_32.lib")

void monitor_proc(uint8_t val) {
    
}

static _Atomic jobject instances[I2C_NUM][MAX_EFUSE];

JNIEXPORT void JNICALL Java_Tps1689_unregisterCallback(JNIEnv *env, jobject obj, jint port_index, jint cbIndex)
{
    if (cbIndex < 0 || cbIndex >= MAX_EFUSE) {
        printf("unregisterCallback INVALID cb index!");
        exit(1);
    }

    if (instances[port_index][cbIndex])
    {
        (*env)->DeleteGlobalRef(env, instances[port_index][cbIndex]);
        instances[port_index][cbIndex] = NULL;
    }
}

void callOutCallback(int port_index, int cbIndex, jboolean newVal)
{
    if (cbIndex < 0 || cbIndex >= MAX_EFUSE || instances[port_index][cbIndex] == NULL) {
        printf("callOutCallback invalid cb index!\n");
        exit(1);
    }

    JNIEnv *env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);

    jclass cls = (*env)->GetObjectClass(env, instances[port_index][cbIndex]);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    // Get method ID: void onOutChanged(boolean)
    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "onOutChanged", "(Z)V");
    if (!callbackMethod)
    {
        printf("Failed to find onOutChanged method in Java object\n");
        Sleep(50);
        exit(1);
    }

    // Call the Java method
    (*env)->CallVoidMethod(env, instances[port_index][cbIndex], callbackMethod, newVal);
}

#if 0
void setOutForIndex(int cbIndex, jboolean outVal)
{
    if (cbIndex < 0 || cbIndex >= MAX_EFUSE || instances[cbIndex].obj == NULL)
        return;

    JNIEnv *env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);

    jfieldID outField = (*env)->GetFieldID(env, instances[cbIndex].cls, "out", "Z");
    if (!outField)
    {
        printf("Failed to find 'out' field in Java\n");
        return;
    }

    (*env)->SetBooleanField(env, instances[cbIndex].obj, outField, outVal);
}
#endif
static bool wait_for_nak[I2C_NUM] = { false, false };

#define EPROM_PAGE_SIZE 32
#define EPROM_SIZE 8192
static struct Eprom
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
    bool active;
} eprom;

static int eprom_stop_count = 0;

static uint16_t expand_bits(uint8_t input) {
    uint16_t result = 0;

    for (int i =0; i < 8; i++) {
        uint8_t bit = (input >> (7-i)) & 1;
        result <<= 2;

        if (bit) {
            result |= 0b11; // represent 1 
        } else{
            result |= 0b00; // represent 2
        }
    }
    return result;
}

void send_to_serial(uint8_t value, uint8_t port_index) {
    uint16_t expanded = expand_bits(value);
    uint8_t buf[2];
    buf[0] = (expanded >> 8) & 0xFF;
    buf[1] = expanded & 0xFF;
    send(i2c_serial_sock[port_index], buf, 2, 0);
}

void send_signal_to_serial(uint8_t value, uint8_t port_index) {
    uint8_t byte_to_send = (0b01000000) | (value & 0x3F);
    send(i2c_serial_sock[port_index], (const char *)&byte_to_send, 1, 0);
}

bool proc_eprom_monitor(uint8_t port_index, uint8_t val) {
    if (!eprom.active || port_index != eprom.port_index)
    {
        return false;
    }

    switch (val)
    {
        case I2C_STOP:
//            printf("EEPROM I2C STOP!\n");
            if (eprom.write_index > -1)
            {
                if (!eprom.send && eprom.write_index > 2) // additional checks just to make sure no issues with I2C
                {
                    eprom_stop_count = 0;
                    uint16_t page_start_addr = eprom.mem_addr & ~(EPROM_PAGE_SIZE - 1);

                    // Optional: Bounds check
                    if (page_start_addr + EPROM_PAGE_SIZE <= EPROM_SIZE)
                    {
#if 0
                        printf("Writing to index : %x", page_start_addr);
                        for (int i = 0; i < EPROM_PAGE_SIZE; i++) {
                            printf("%x, ", eprom.write_page[i]);
                        }
                        printf("\n");
#endif
                       // printf("eprom write index on write: %d\n", eprom.write_index);
                        memcpy(&eprom.mem[page_start_addr], eprom.write_page, EPROM_PAGE_SIZE);
                    }
                    else
                    {
                        printf("EEPROM MEM WRITE OUT OF BOUNDS!\n");
                        // Handle error: out-of-bounds write attempt
                        exit(1);
                    }
                } else {
                    printf("EEPROM invalid STOP, send: %d, write index: %d\n", eprom.send, eprom.write_index);
                    exit(1);
                }
                eprom.write_index = -1;
                return true;
            } else if (eprom.send) { // actively sending
                eprom.send = false;
               // eprom.read_index = -1;
                return true;
            }
            break;
        case I2C_REPEATED_START:
            if (eprom.write_index > -1) 
            {
                if (!eprom.send && eprom.write_index == 2)
                {
                    eprom_stop_count = 0;
                    eprom.write_index = -1;
                    // just and addr write for reading
                } else {
                    printf("EEPROM invalid RSTART, send: %d, write index: %d\n", eprom.send, eprom.write_index);
                    exit(1);
                }
                return true;
            } else if (eprom.send) {
                printf("EEPROM invalid RSTART while sending send %d, write index: %d\n", eprom.send);
                exit(1);
            }
            break;
        case I2C_ACK: // what about FACK ??
            if (eprom.send && eprom.read_index >= 0)
            {
               wait_for_nak[port_index] = false; // for a stop condition

#ifdef FACK_ENABLE
#if 0
              //  check to handle AK as NACK for FACK
               if (eprom.read_index == 0 /*|| eprom.read_index==31*/)
               {
                   fd_set readfds;
                   FD_ZERO(&readfds);
                   FD_SET(i2c_monitor_sock[port_index], &readfds);

                   struct timeval timeout;
                   timeout.tv_sec = 0;
                   timeout.tv_usec = 100000; // 0 = non-blocking poll

                   int result = select(0, &readfds, NULL, NULL, &timeout);
                   if (result > 0 && FD_ISSET(i2c_monitor_sock[port_index], &readfds))
                   {
                       // ✅ Data is available to read
                       wait_for_stop[port_index] = true;
                     //  printf("eprom fack data in socket!\n");
                    //   eprom_stop_count = 0;
                       return true;
                   }
                   else if (result == 0)
                   {
                       // ⏱️ No data available (socket not ready)
                      // printf("eprom fack no data in socket!\n");
                   }
                   else
                   {
                       // ❌ select() error
                       int err = WSAGetLastError();
                       // Handle error
                       printf("Select error!: %d\n", err);
                       exit(1);
                   }
                  // wait_for_stop[port_index] = true;
                 //  eprom_stop_count = 0;
                   //return true;
               }
               else if (eprom.read_index == 31) {
                   wait_for_stop[port_index] = true;
                   return true;
               }
#endif
#endif

                uint8_t byte_to_send = eprom.mem[eprom.mem_addr];
                eprom.mem_addr++;
                if (eprom.mem_addr >= EPROM_SIZE) // roll over
                {
                    eprom.mem_addr = 0;
                }
                
               // send(i2c_serial_sock[port_index], (const char *)&byte_to_send, 1, 0);
                send_to_serial(byte_to_send, port_index);
                eprom.read_index++;
                
                if (eprom.read_index == 31) {
                    wait_for_nak[port_index] = true;
                }
                
                return true;
            }
            else
            {
                printf("recieved EROM AK when not in send %d or invalid read index! %d:\n", eprom.send, eprom.read_index);
                exit(1);
            }
            break;
        case I2C_NACK:
            if (eprom.send) {
                wait_for_nak[port_index] = false;
                return true;
            } else {
                printf("recieved EROM NAK when not in send!\n");
                exit(1);
            }
            break;
        default:
            break;
    }
    return false;
}

static void proc_i2c_monitor(uint8_t val, uint8_t port_index) {
    switch (val) {
            case I2C_STOP: /* TBD Group cmd */
            case I2C_REPEATED_START:
                //EnterCriticalSection(&cs[port_index]);
                if (currEfuse[port_index] == NULL)
                {
                    if (proc_eprom_monitor(port_index, val))
                    {
                        //LeaveCriticalSection(&cs[port_index]);
                        break;
                    }

                    printf("[Monitor] error: recieved monitor %d but no active I2C\n", val);
                    exit(1);
                }
                if (val == I2C_STOP) { // for stop clear xmit count
                    currEfuse[port_index]->xmit_count = 0;
                   
                    
                    /* proc the command before clearing */
                    switch (currEfuse[port_index]->command_id) {
                        case OPERATION:
#ifdef PEC_BYTE
                            currEfuse[port_index]->op = currEfuse[port_index]->recv_op;
#endif
                            callOutCallback(port_index, currEfuse[port_index]->index, (currEfuse[port_index]->op & 0x80 ? JNI_FALSE : JNI_TRUE));
                            break;
                    }
#ifdef PEC_BYTE
                    currEfuse[port_index]->crc = 0x0;
                    //  printf("\nCRC reset!\n");
#endif
                }

                currEfuse[port_index] = NULL; // let it readdress!
                                              // currEfuse->xmit_count = 0; for stop?
                //LeaveCriticalSection(&cs[port_index]);
                break;
            case I2C_ACK:
                //EnterCriticalSection(&cs[port_index]);
                if (currEfuse[port_index] == NULL)
                {
                    if (proc_eprom_monitor(port_index, val))
                    {
                        //LeaveCriticalSection(&cs[port_index]);
                        break;
                    }
                    printf("[Monitor] error: recieved monitor ACK but no active I2C\n");
                    exit(1);
                }

                if (currEfuse[port_index]->recv)
                {
                    printf("SLAVE RECIEVED ACK WHILE RECIEVING!\n");
                    exit(1);
                }

                switch (cmd_type(currEfuse[port_index]->command_id))
                {
                case READ_WORD:

                    switch (currEfuse[port_index]->xmit_count)
                    {
                    case 2:
                    {
                        // send low byte
                        // send an ack
                        uint8_t byte_to_send = getHighByte(port_index); // any byte you want to send
#ifdef PEC_BYTE
                            crc8_smbus(byte_to_send, port_index);
#else
                            wait_for_nak[port_index] = true; // crc pending
#endif
                           // send(i2c_serial_sock[port_index], (const char *)&byte_to_send, 1, 0);
                            send_to_serial(byte_to_send, port_index);
                            currEfuse[port_index]->xmit_count++;
                            break;
                        }
#ifdef PEC_BYTE
                        case 3: // PEC Byte
                        {
                            wait_for_nak[port_index] = true; // crc pending
                            currEfuse[port_index]->xmit_count++;
                            uint8_t byte_to_send = currEfuse[port_index]->crc; // any byte you want to send
                          //  send(i2c_serial_sock[port_index], (const char *)&byte_to_send, 1, 0);
                           send_to_serial(byte_to_send, port_index);
                           break;
                        }
#endif
                        default:
#ifdef FACK_ENABLE
                            if (wait_for_nak[port_index]) { // because of an edge case where FACK is always 0 process as a NAK if AK is recieved instead
                                currEfuse[port_index]->xmit_count = 0;
                                wait_for_nak[port_index] = false;
                                break;
                            }
#endif
                            printf("[Monitor] READ_WORD Invalid xmit count on slave address match tx: %d?\n", currEfuse[port_index]->xmit_count);
                            exit(1);
                        }
                    break;
                case READ_WRITE_BYTE:
                    switch (currEfuse[port_index]->xmit_count)
                    {
#ifdef PEC_BYTE
                    case 2: // PEC Byte
                    {
                        wait_for_nak[port_index] = true; // crc pending
                        uint8_t byte_to_send = currEfuse[port_index]->crc; // any byte you want to send
                       // send(i2c_serial_sock[port_index], (const char *)&byte_to_send, 1, 0);
                        send_to_serial(byte_to_send, port_index);
                        currEfuse[port_index]->xmit_count++;
                        break;
                    }
#endif
                    default:
#ifdef FACK_ENABLE
                        if (wait_for_nak[port_index])
                        { // because of an edge case where FACK is always 0 process as a NAK if AK is recieved instead
                            currEfuse[port_index]->xmit_count = 0;
                            wait_for_nak[port_index] = false;
                            break;
                        }
#endif
                        printf("[Monitor] Invalid xmit count on slave address match tx: %d?\n", currEfuse[port_index]->xmit_count);
                        exit(1);
                      
                    }
                    break;
                default:
                    printf("[Monitor] unkown command type for cmd: %d?\n", currEfuse[port_index]->command_id);
                    exit(1);
                }
                //wait_for_monitor = false; // revisit for CRC!
                //LeaveCriticalSection(&cs[port_index]);
                break;
            case I2C_NACK: // after master NACK on last byte should come stop
                //EnterCriticalSection(&cs[port_index]);
                if (currEfuse[port_index] == NULL)
                {
                    if (proc_eprom_monitor(port_index, val))
                    {
                        //LeaveCriticalSection(&cs[port_index]);
                        break;
                    }
                    printf("[Monitor] error: recieved monitor NACK but no active I2C\n");
                    exit(1);
                }
                if (currEfuse[port_index]->recv)
                {
                    printf("SLAVE RECIEVED NACK WHILE RECIEVING!\n");
                    exit(1);
                }
                // CHECK?
                // currEfuse->recv = false;
                currEfuse[port_index]->xmit_count = 0;
                wait_for_nak[port_index] = false;
                //LeaveCriticalSection(&cs[port_index]);
                break;
            default:
                printf("[Monitor] error: Unkown Signal!!!\n");
                exit(1);
            }
}

SOCKET connect_with_retry(const char *host, int port, const char *name) {
    SOCKET sock;
    struct sockaddr_in server;
    
    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET) {
        printf("[%s] Socket creation failed. Error Code: %d\n", name, WSAGetLastError());
        exit(1);
    }

    server.sin_addr.s_addr = inet_addr(host);
    server.sin_family = AF_INET;
    server.sin_port = htons(port);

    printf("[%s] Connecting to %s:%d...\n", name, host, port);

    while (connect(sock, (struct sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        //printf("[%s] Waiting for server...\n", name);
        Sleep(1000);  // Wait 1 second before retry
    }

    printf("[%s] Connected successfully: port: %d!\n", name, port);
    return sock;
}

#define I2C_A1_AD_MASK                           (0xFEU)
#define I2C_A1_AD_SHIFT                          (1U)
#define I2C_A1_GET_AD(val) (((val) & I2C_A1_AD_MASK) >> I2C_A1_AD_SHIFT)
#define RESP_SLP 50

bool read_only(uint8_t port_index) {
    switch (currEfuse[port_index]->command_id)
    {
    case READ_VIN:
    case READ_VOUT:
    case READ_IIN:
        return true;
    }
    return false;
}


bool proc_eprom(uint8_t val, uint8_t port_index) {
    // TODO should we check if eprom exists in circuit ?
    if (!eprom.active || eprom.port_index != port_index) // not connected to the I2C channel
    {
        return false;
    }

    if (eprom.write_index > -1)
    { // write op
       // printf("eprom.write_index > -1!: %d\n", /*eprom.write_index*/ val);
        if (eprom.send) { // should never get here but just incase
            printf("EPROM in send when write_index > -1");
            exit(1);
        }
        
        switch (eprom.write_index)
        {
            case 0: // low Addr
//                printf ("eprom low addr: %d\n", val);
                eprom.mem_addr = (eprom.mem_addr & 0xFF00) | val;
                eprom.write_index++;
                break;
            case 1:
                
                eprom.mem_addr = (eprom.mem_addr & 0x00FF) | ((uint16_t)(val & 0xF8) << 8);

                if (eprom.mem_addr >= EPROM_SIZE)
                {
                    printf("Eprom Op Addr Violation!: %d\n", eprom.mem_addr);
                    exit(1);
                }

                uint16_t page_start_addr = eprom.mem_addr & ~(EPROM_PAGE_SIZE - 1);
                // load into internal page buffer
                memcpy(eprom.write_page, &eprom.write_page[page_start_addr], EPROM_PAGE_SIZE);
                eprom.write_index++;
//                printf("eprom high addr: %d, idx: %d\n", val, eprom.write_index);
                eprom_stop_count = 0;
                break;
            default:
                uint8_t page_offset = eprom.mem_addr % EPROM_PAGE_SIZE;
                eprom.write_page[page_offset] = val;
                // Increment only the lower 5 bits of mem_addr (i.e., page offset) with wraparound
                eprom.mem_addr = (eprom.mem_addr & ~(EPROM_PAGE_SIZE - 1)) | ((page_offset + 1) % EPROM_PAGE_SIZE);
                eprom.write_index++;
                break;
        }
        // send an ack
        send_signal_to_serial(I2C_ACK, port_index);
        return true;
    } else { // should we check if we are actively reading ?
        if (eprom.dev_addr == I2C_A1_GET_AD(val)) // START + ADDR
        {
  //          printf("Eprim Addr match!\n");
            if (val & 1)
            {
                eprom.send = true; //tx
            }
            else
            {
                eprom.write_index = 0; // init write index
                eprom.send = false; // slave recv
            }
            // send an ack
            send_signal_to_serial(I2C_ACK, port_index);

            if (eprom.send) { // send membyte
              //  printf("Eprim Addr send! : 0x%x\n", eprom.mem[eprom.mem_addr]);
                uint8_t byte_to_send = eprom.mem[eprom.mem_addr];
                eprom.mem_addr++;
                if (eprom.mem_addr >= EPROM_SIZE) // roll over
                {
                    eprom.mem_addr = 0;
                }
                wait_for_nak[port_index] = true; // for a stop condition
                eprom.read_index = 0;
              //  printf("s: %d\n", byte_to_send);
                //send(i2c_serial_sock[port_index], (const char *)&byte_to_send, 1, 0);
                send_to_serial(byte_to_send, port_index);
            }
            return true;
        }
    }
    return false;
}

#define EEPROM_BYTE_STOP_WAIT 500000

static uint8_t decode_bits(uint16_t encoded) {
    uint8_t result = 0;
    for (int i = 0; i < 8; i++) {
        uint8_t pair = (encoded >> ((7-i)*2)) & 0b11; // extract 2 bits
        result <<= 1;
        if (pair == 0b11) {
            result |= 1;
        } else {
            result |= 0;
        }
    }
    return result;
}

int i2c_main(int port_index) {
    int port = i2c_port[port_index];

  //  InitializeCriticalSection(&cs[port_index]);
    WSADATA wsa;
  //  SOCKET monitor_sock;
    DWORD thread_id;  

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("WSAStartup failed. Error Code: %d\n", WSAGetLastError());
        exit(1);
    }

    // Connect to both sockets with retry
    i2c_serial_sock[port_index] = connect_with_retry("127.0.0.1", port, "I2C");

    // for testing should be written to by esim
#if 0 
    efuses[0].addr = TEST_ADDR;
    efuses[0].command_id = 0x0;
    efuses[0].recv = false;
    efuses[0].xmit_count = 0;
    efuses[0].Vin = 28;
#endif

    uint8_t recv_buff;
    bool recv_buff_val = false;

    while (true) {
        unsigned char buffer[10];
        int bytes = recv(i2c_serial_sock[port_index], buffer, 1, 0);
        if (bytes > 1) {
            printf("[Serial] error recieved more than 1 byte!\n");
            exit(1);
        }

        if (bytes == 1) {
            uint8_t val;
            if (!recv_buff_val) {
                if ((buffer[0] >> 6) == 0b01)
                { // signal
                    proc_i2c_monitor((buffer[0] & 0x3F), port_index);
                } else {
                    recv_buff = buffer[0];
                    recv_buff_val = true;
                }
                continue;
            } else {
                uint16_t expanded = ((uint16_t)recv_buff << 8) | buffer[0];
                val = decode_bits(expanded);
                recv_buff_val = false;
            }

           // buffer[bytes] = '\0';
#ifdef I2C_DEBUG
            printf("[Serial] Received: %d, size: %d\n", val, bytes);
#endif
          //  uint8_t val = buffer[0];
            bool wait = true;
            while (wait) {
                wait = false;
                //EnterCriticalSection(&cs[port_index]);

                if (currEfuse[port_index] == NULL) { // START + ADDR

                    if (proc_eprom(val, port_index))
                    { // currefuse will remain null if eeprom is active
                        //LeaveCriticalSection(&cs[port_index]);
                        continue;
                    }

                    for (int i=0; i<MAX_EFUSE; i++) {
                        if (efuses[port_index][i].empty) {
                            continue;
                        }

                        if (efuses[port_index][i].addr == I2C_A1_GET_AD(val))
                        {
#ifdef I2C_DEBUG
                            printf("[Serial] Addr Match!\n");
#endif
                            currEfuse[port_index] = &efuses[port_index][i];

                            if (val & 1) {
                                currEfuse[port_index]->recv = false;
                            } else {
                                currEfuse[port_index]->recv = true; // slave recv
                            }
                            // update crc
#ifdef PEC_BYTE
                            crc8_smbus(val, port_index);
#endif
                                // send an ack
                            send_signal_to_serial(I2C_ACK, port_index);
                            //Sleep(RESP_SLP);
                        
                            if (!currEfuse[port_index]->recv) {
#ifdef I2C_DEBUG
                                printf("Master expecting data from slave!\n");
#endif
                                switch (cmd_type(currEfuse[port_index]->command_id))
                                {
                                case READ_WORD:
                                
                                    if (currEfuse[port_index]->xmit_count == 1) {
                                        // send low byte
                                        // send low byte
                                        uint8_t byte_to_send = getLowByte(port_index);
#ifdef PEC_BYTE
                                        crc8_smbus(byte_to_send, port_index);
#endif
                                        //send(i2c_serial_sock[port_index], (const char *)&byte_to_send, 1, 0);
                                        send_to_serial(byte_to_send, port_index);
                                        currEfuse[port_index]->xmit_count++;
                                        
                                    } else {
                                        printf("[Serial] Word Invalid xmit count on slave address match tx: %d?\n", currEfuse[port_index]->xmit_count);
                                        exit(1);
                                    }
                                    
                                    break;
                                case READ_WRITE_BYTE:
#ifdef I2C_DEBUG
                                    printf("Read write byte! MASTER \n");
#endif
                                    if (currEfuse[port_index]->xmit_count == 1)
                                    {
                                        // send low byte
                                        // send an ack
                                        uint8_t byte_to_send = getRegByteVal(port_index);
#ifdef PEC_BYTE
                                        crc8_smbus(byte_to_send, port_index);
#else
                                        wait_for_nak[port_index] = true; // crc pending
#endif
#ifdef I2C_DEBUG
                                        printf("Sending val: %d\n", byte_to_send);
#endif
                                        //send(i2c_serial_sock[port_index], (const char *)&byte_to_send, 1, 0);
                                        send_to_serial(byte_to_send, port_index);
                                        currEfuse[port_index]->xmit_count++;
                                        
                                    }
                                    else
                                    {
                                        printf("[Serial] Byte Invalid xmit count on slave address match tx: %d?\n", currEfuse[port_index]->xmit_count);
                                        exit(1);
                                    }
                                    break;

                                default:
                                    printf("[Serial] unkown command type for cmd: %d?\n", currEfuse[port_index]->command_id);
                                    exit(1);
                                }
                            }
                        }
                    }
                } else {
                    if (currEfuse[port_index]->recv) { 
                        // TBD PEC Byte
                        switch(currEfuse[port_index]->xmit_count) {
                            case 0: // first is always subaddress
                                currEfuse[port_index]->command_id = val; // How to know if we wait for a repeated start for write command?
#ifdef PEC_BYTE
                                crc8_smbus(val, port_index);
#endif
                                break;
                            case 1:

                                switch (cmd_type(currEfuse[port_index]->command_id))
                                {
                                    case READ_WRITE_BYTE:
                                        setRegByteVal(val, port_index);
#ifdef PEC_BYTE
                                        crc8_smbus(val, port_index);
#else
#endif

                                        break;
                                    default:
                                        printf("[Serial] unkown command type for tx xmit count cmd: %d, xmit: %d?\n", currEfuse[port_index]->command_id, currEfuse[port_index]->xmit_count);
                                        Sleep(50);
                                        exit(1);
                                }
                                break;
                            case 2:

                                switch (cmd_type(currEfuse[port_index]->command_id))
                                {
#ifdef PEC_BYTE
                                case READ_WRITE_BYTE:
                                    // crc byte
                                    if (val == currEfuse[port_index]->crc) {
                                        // send an ack
                                        send_signal_to_serial(I2C_ACK, port_index);
                                    } else {
                                        printf("CRC DID NOT MATCH!!!!\n");
                                        exit(1); // for now exit...
                                        // send an nack

                                        /* Flushes the command code and any received data */
                                        currEfuse[port_index]->command_id = 0x0;
                                        currEfuse[port_index]->recv_op = currEfuse[port_index]->op;
                                        /* TBD
                                         * Sets the CML_ERR bit in the STATUS_BYTE register
                                         * Sets the INV_PEC bit in the STATUS_CML register
                                         * Notifies the controller of a fault condition by pulling the SMBA# line low
                                         */
                                    }
                                    
                                    break;
#endif
                                default:
                                    printf("[Serial] 1 invalid xmit count for tx cmd: %d, xmit: %d?\n", currEfuse[port_index]->command_id, currEfuse[port_index]->xmit_count);
                                    Sleep(50);
                                    exit(1);
                                }
                                break;

                            default:
                                printf("[Serial] 2 invalid xmit count for tx cmd: %d, xmit: %d?\n", currEfuse[port_index]->command_id, currEfuse[port_index]->xmit_count);
                                Sleep(50);
                                exit(1);
                        }
                        currEfuse[port_index]->xmit_count++;
                        // send an ack
                        send_signal_to_serial(I2C_ACK, port_index);
                    } else {
                        printf("[Serial] Slave rx while tx, exiting!\n");
                        //wait = true;
                        exit(1);
                        //Sleep(1);
                        //wait = true;
                    }
                }
                //LeaveCriticalSection(&cs[port_index]);
            }
        } else {
            printf("[Serial] Broke from read with zero bytes?\n");
            exit(1);
        }
    }

    // Cleanup
  //  DeleteCriticalSection(&cs[port_index]);
    closesocket(i2c_serial_sock[port_index]);
    WSACleanup();
    return 0;
}

DWORD WINAPI i2cloop(LPVOID param) {
    int port_index = *((int *)param);
    i2c_main(port_index);
}

int createI2cPort(int portIn)
{
    // TBD handle removal/delete of port?
    for (int i = 0; i < I2C_NUM; i++)
    {
        if (i2c_port[i] == portIn)
        {
            printf("I2C Port %d already created!\n", portIn);
            return i;
        }

        if (i2c_port[i] == 0)
        {
            i2c_port[i] = portIn;

            // init all efuse for the index
            for (int j = 0; j < MAX_EFUSE; j++)
            {
                efuses[i][j].empty = true;
            }

            HANDLE i2c_thread = CreateThread(NULL, 0, i2cloop, &i, 0, NULL);
            if (i2c_thread == NULL)
            {
                printf("Failed to create I2C thread. Error Code: %d\n", GetLastError());
                Sleep(50);
                exit(1);
            }
            printf("Created I2C thread for port: %d!\n", portIn);
            return i;
        }
    }

    printf("Ran out of I2C ports should not be more than %d\n", I2C_NUM);
    Sleep(50);
    exit(1);
}

JNIEXPORT int JNICALL Java_Tps1689_i2cPort(JNIEnv *env, jobject obj, jint portIn)
{
    return createI2cPort(portIn);
}

JNIEXPORT int JNICALL Java_Eeprom_i2cPort(JNIEnv *env, jobject obj, jint portIn)
{
    eprom.port_index = createI2cPort(portIn);
    eprom.active = true;
    return eprom.port_index;
}

JNIEXPORT void JNICALL Java_Eeprom_setAddr(JNIEnv *env, jobject obj, jint addr)
{
    eprom.dev_addr = addr;
    printf("Set eprom addr: 0x%x\n", eprom.dev_addr);
}

DWORD WINAPI io_loop(LPVOID param);

BOOL APIENTRY DllMain(HMODULE hModule,
                      DWORD  ul_reason_for_call,
                      LPVOID lpReserved) {
    switch (ul_reason_for_call) {
        case DLL_PROCESS_ATTACH:
            // Called when the DLL is loaded (e.g., via System.loadLibrary)
            /*HANDLE monitor_thread = CreateThread(NULL, 0, i2cloop, NULL, 0, NULL);
            if (monitor_thread == NULL) {
                printf("Failed to create main thread loop: %d\n", GetLastError());
            }*/
            eprom.active = false;
            // iniit eeprom
            eprom.dev_addr = 0x50; // test addr
            eprom.write_index = -1;
            eprom.read_index = -1;
            eprom.mem_addr = 0;

            HANDLE adc_thread = CreateThread(NULL, 0, io_loop, NULL, 0, NULL);
            if (adc_thread == NULL)
            {
                printf("Failed to create io loop thread. Error Code: %d\n", GetLastError());
                Sleep(50);
                exit(1);
            }

            printf("Backend Loaded!\n");
            break;

        case DLL_THREAD_ATTACH:
        case DLL_THREAD_DETACH:
        case DLL_PROCESS_DETACH:
            break;
    }
    return TRUE;
}

JNIEXPORT void JNICALL Java_Tps1689_registerCallback(JNIEnv *env, jobject thisObj, jint port_index, jint cbIndex)
{
    if (cbIndex < 0 || cbIndex >= MAX_EFUSE) {
        printf("INVALID CB INDEX registerCallback!\n");
        exit(1);
    }

    if (!jvm)
    {
        (*env)->GetJavaVM(env, &jvm);
    }

    instances[port_index][cbIndex] = (*env)->NewGlobalRef(env, thisObj);

    printf("Registered Java object for cb_index %d\n", cbIndex);
}

/* Expectation is emulator is only started after CBs created ! no mutex!!*/
JNIEXPORT jint JNICALL Java_Tps1689_loadCb(JavaVM *vm, void *reserved, jint port_index) {  
    for (int index = 0; index < MAX_EFUSE; index++) {
        
        if (!efuses[port_index][index].empty) {
            continue;
        }
        efuses[port_index][index].command_id = 0x0;
        efuses[port_index][index].recv = false;
        efuses[port_index][index].xmit_count = 0;
        efuses[port_index][index].Vin = 28;
        efuses[port_index][index].op = 0x80;
        efuses[port_index][index].recv_op = 0x80;
        efuses[port_index][index].index = index;
        efuses[port_index][index].crc = 0x0;
        // TBD should be set by sim
        
        // default address
        efuses[port_index][index].addr = 0x40;
    
        efuses[port_index][index].empty = false;
        printf("Loaded Cb!, index: %d, addr: %x\n", index, efuses[port_index][index].addr);
        return index;
    }
    
    printf("Failed to load efuse!\n");
    exit(1);
}

// JNI del has problem if not deleted in order of creating!
JNIEXPORT void JNICALL Java_Tps1689_delCb(JNIEnv *env, jobject obj, jint port_index, jint index) {
    if (index < 0 || index >= MAX_EFUSE) {
        printf("Invalid index for deletion: %d\n", index);
        exit(1);
    }
    
    if (efuses[port_index][index].empty) {
        
        printf("Del cb called on empty EFUSE!!!\n");
        exit(1);
    }

    efuses[port_index][index].empty = true;

    printf("removed CbL index: %d\n", index);
}

// JNI del has problem if not deleted in order of creating!
JNIEXPORT void JNICALL Java_Tps1689_updateCb(JNIEnv *env, jobject obj, jint port_index, jint index, jdouble Vin, jdouble Vout, jdouble VinCurr)
{
    if (index < 0 || index >= MAX_EFUSE)
    {
        printf("Invalid index for updateCb: %d\n", index);
        exit(1);
    }

    if (port_index < 0 || port_index >= I2C_NUM)
    {
        printf("INVALID port INDEX updateCb!\n");
        exit(1);
    }

    //EnterCriticalSection(&cs[port_index]);
    if (efuses[port_index][index].empty)
    {
        printf("Update called on EMPTY efuse!\n");
        exit(1);
    }

//    if (port_index == 1 && efuses[port_index][index].addr == 0x42)
  //  {
   //     printf("updating cb: port: %d, index: %d, vincurr: %d\n", port_index, index, VinCurr);
   // }
    efuses[port_index][index]
        .VinJava = Vin;
    efuses[port_index][index].VoutJava = Vout;
    efuses[port_index][index].VinCurrJava = VinCurr;
    //LeaveCriticalSection(&cs[port_index]);
    //printf("updated CbL index: %d, Vin: %d\n", index, Vin);
}

// JNI del has problem if not deleted in order of creating!
JNIEXPORT void JNICALL Java_Tps1689_updateCbAddr(JNIEnv *env, jobject obj, jint port_index, jint index, jint addr)
{
    if (index < 0 || index >= MAX_EFUSE)
    {
        printf("Invalid index for updateCb: %d\n", index);
        exit(1);
    }

    if (port_index < 0 || port_index >= I2C_NUM)
    {
        printf("INVALID port INDEX updateCb!\n");
        exit(1);
    }

    //EnterCriticalSection(&cs[port_index]);
    if (currEfuse[port_index] != NULL) {
        printf("Address should not be updated when Emulator is running ?!\n");
        exit(1);
    }
    if (efuses[port_index][index].empty)
    {
        printf("Addr Update called on EMPTY efuse!\n");
        exit(1);
    }
    efuses[port_index][index].addr = addr;
    //LeaveCriticalSection(&cs[port_index]);
    printf("updated CbL index: %d, addr: %x\n", index, addr);
}

#define ADC_NUM 2
static _Atomic jobject adc_jinst[ADC_NUM];
static _Atomic int adc_port[ADC_NUM] = {0, 0};
static _Atomic SOCKET adc_sock[ADC_NUM] = { SOCKET_ERROR, SOCKET_ERROR };

enum
{
    ADC_1_CONVERT,
    ADC_2_CONVERT,
    ADC_RESOLUTION
};
    

void callAdcConvert1Callback(int port_index, jint channel)
{
    if (port_index < 0 || port_index >= ADC_NUM)
    {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (adc_jinst[port_index] == NULL)
    {
        printf("callOutCallback ignored ADC port %d pin not registered! check if pin exists in circuit!\n", port_index);
        exit(1); // should we exit ?
    }

    JNIEnv *env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);

    jclass cls = (*env)->GetObjectClass(env, adc_jinst[port_index]);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    // Get method ID: void onOutChanged(boolean)
    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "startConvert1", "(I)V");
    if (!callbackMethod)
    {
        printf("Failed to find startConvert1 method in Java object\n");
        Sleep(50);
        exit(1);
    }

    // Call the Java method
    (*env)->CallVoidMethod(env, adc_jinst[port_index], callbackMethod, channel);
}

void callAdcConvert2Callback(int port_index, jint channel)
{
    if (port_index < 0 || port_index >= ADC_NUM)
    {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (adc_jinst[port_index] == NULL)
    {
        printf("callOutCallback ignored ADC port %d pin not registered! check if pin exists in circuit!\n", port_index);
        exit(1); // should we exit ?
    }

    JNIEnv *env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);

    jclass cls = (*env)->GetObjectClass(env, adc_jinst[port_index]);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    // Get method ID: void onOutChanged(boolean)
    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "startConvert2", "(I)V");
    if (!callbackMethod)
    {
        printf("Failed to find startConvert2 method in Java object\n");
        Sleep(50);
        exit(1);
    }

    // Call the Java method
    (*env)->CallVoidMethod(env, adc_jinst[port_index], callbackMethod, channel);
}

void callAdcResolutionCallback(int port_index, jint resolution)
{
    if (port_index < 0 || port_index >= ADC_NUM)
    {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (adc_jinst[port_index] == NULL)
    {
        printf("callOutCallback ignored ADC port %d pin not registered! check if pin exists in circuit!\n", port_index);
        exit(1); // should we exit ?
    }

    JNIEnv *env;
    (*jvm)->AttachCurrentThread(jvm, (void **)&env, NULL);

    jclass cls = (*env)->GetObjectClass(env, adc_jinst[port_index]);
    if (!cls)
    {
        printf("Failed to get object class during callback\n");
        exit(1);
    }

    // Get method ID: void onOutChanged(boolean)
    jmethodID callbackMethod = (*env)->GetMethodID(env, cls, "setResolution", "(I)V");
    if (!callbackMethod)
    {
        printf("Failed to find setResolution method in Java object\n");
        Sleep(50);
        exit(1);
    }

    // Call the Java method
    (*env)->CallVoidMethod(env, adc_jinst[port_index], callbackMethod, resolution);
}

DWORD WINAPI adc_loop(LPVOID param)
{
    int port_index = *((int *)param);
    int port = adc_port[port_index];
    SOCKET sock;
    struct sockaddr_in server;

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET)
    {
        printf("[%d] Socket creation failed. Error Code: %d\n", port, WSAGetLastError());
        exit(1);
    }

    server.sin_addr.s_addr = inet_addr(host);
    server.sin_family = AF_INET;
    server.sin_port = htons(port);

    printf("ADC Connect %d...\n", port);

    while (connect(sock, (struct sockaddr *)&server, sizeof(server)) == SOCKET_ERROR)
    {
        // printf("[%s] Waiting for server...\n", name);
        Sleep(1000); // Wait 1 second before retry
    }

    adc_sock[port_index] = sock; // TBD check if write is necessary ?
    printf("[%d] Connected successfully!\n", port);
    unsigned char buffer[10];
    // run ADC loop !
    while (true)
    {
        int bytes = recv(sock, buffer, 1, 0);

        if (bytes == 1) {   
            // TBD ADC Conversion request?
            uint8_t val = buffer[0];
            uint8_t cmd = val & 0x07;
           // printf("RECV from ADC: %d\n", val);

            switch(cmd) {
                case ADC_1_CONVERT:
                  //  printf("ADC SC1 convert!\n");
                    // get channel value ...
                    uint8_t channel = (val >> 3) & 0x1F;
                 //   printf("Recv channel: %d\n", channel);
                    callAdcConvert1Callback(port_index, channel);
                    break;
                case ADC_2_CONVERT:
                {
                   // printf("ADC channel group 2 convert!\n");
                    uint8_t channel = (val >> 3) & 0x1F;
                    // printf("Recv channel: %d\n", channel);
                    callAdcConvert2Callback(port_index, channel);
                    break;
                }
                case ADC_RESOLUTION:
                    uint8_t resolution = (val >> 3) & 0x1F;
                    callAdcResolutionCallback(port_index, resolution);
                default:
                    break;                
            }
            
        } else {
            printf("[ADC: %d] error recieved %d bytes!\n", port_index, bytes);
            exit(1);
        }

    }

    return 0;
}


void sendAdcConvert(int port_index, uint16_t val, bool convert1)
{
    if (adc_sock[port_index] == SOCKET_ERROR)
    {
        printf("Ignoring GPIO send sock is not connected!\n");
        return;
    }

    uint8_t byte_to_send = convert1 ? ADC_1_CONVERT : ADC_2_CONVERT; // any byte you want to send
    send(adc_sock[port_index], (const char *)&byte_to_send, 1, 0);

    // send value:
    send(adc_sock[port_index], (const char *)&val, sizeof(val), 0);
}

JNIEXPORT void JNICALL Java_K22ADC0Elm_sendAdcConvert1(JNIEnv *env, jobject obj, jint port_index, jint val)
{
    sendAdcConvert(port_index, val, true);
}

JNIEXPORT void JNICALL Java_K22ADC0Elm_sendAdcConvert2(JNIEnv *env, jobject obj, jint port_index, jint val)
{
    sendAdcConvert(port_index, val, false);
}

/*
JNIEXPORT void JNICALL Java_K22ADC0Elm_sendAdcConvert1(JNIEnv *env, jobject obj, jint port_index, jint val)
{
    sendAdcConvert(port_index, val, true);
}*/

int createAdcThread(int portIn)
{
    // TBD handle removal/delete of port?
    for (int i = 0; i < ADC_NUM; i++)
    {
        if (adc_port[i] == portIn)
        {
            printf("adc Port %d already created!\n", portIn);
            return i;
        }

        if (adc_port[i] == 0)
        {
            // init to nulls
            atomic_store(&adc_jinst[i], NULL);

            adc_port[i] = portIn;
            HANDLE adc_thread = CreateThread(NULL, 0, adc_loop, &i, 0, NULL);
            if (adc_thread == NULL)
            {
                printf("Failed to create adc thread. Error Code: %d\n", GetLastError());
                Sleep(50);
                exit(1);
            }
            printf("Created adc thread for port: %d!\n", portIn);
            return i;
        }
    }

    printf("Ran out of adc ports should not be more than %d\n", ADC_NUM);
    Sleep(50);
    exit(1);
}

JNIEXPORT int JNICALL Java_K22ADC0Elm_adcPort(JNIEnv *env, jobject obj, jint portIn)
{
    createAdcThread(portIn);
}

JNIEXPORT void JNICALL Java_K22ADC0Elm_registerCallback(JNIEnv *env, jobject thisObj, jint port_index)
{ 
     if (port_index < 0 || port_index >= ADC_NUM) {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (!jvm)
    {
        (*env)->GetJavaVM(env, &jvm);
    }

    if (adc_jinst[port_index] == NULL) {
        adc_jinst[port_index] = (*env)->NewGlobalRef(env, thisObj);
        printf("Registered ADC Java object for port %d\n", port_index);
    } else {
        printf("ADC  already registered!!!, check for conflicting ADC %d in circuit!\n", port_index);
        exit(1);
    }
}

JNIEXPORT void JNICALL Java_K22ADC0Elm_unregisterCallback(JNIEnv *env, jobject obj, jint port_index)
{
    if (port_index < 0 || port_index >= ADC_NUM) {
        printf("INVALID port INDEX registerCallback!\n");
        exit(1);
    }

    if (adc_jinst[port_index] != NULL)
    {
        (*env)->DeleteGlobalRef(env, adc_jinst[port_index]);
        adc_jinst[port_index] = NULL;
        printf("unregistered ADC Java object for port %d\n", port_index);
    }
}

