#include "i2c.h"
#include <stdalign.h>

// commands
#define READ_VIN 0x88
#define READ_VOUT 0x8B
#define READ_IIN 0x89
#define OPERATION 0x01
#define VIREF 0xE0
#define OC_TIMER 0xE6
#define RETRY_CONFIG 0xE7
#define INS_DLY 0xF9
#define VIN_OV_FLT 0x55
#define VIN_UV_WARN 0x58
#define VIN_UV_FLT 0x59
#define VOUT_PGTH 0x5F
#define STATUS_BYTE 0x78
#define STATUS_WORD 0x79
#define STATUS_IN 0x7C
#define STATUS_OUT 0X7A
#define VIN_OV_WARN 0x57
#define VOUT_UV_WARN 0x43
#define OT_WARN 0x51
#define PIN_OP_WARN 0x6B // TODO
#define DEVICE_CONFIG 0xE4 // TODO
#define RESTORE_FACTORY_DEFAULTS 0x12
#define SMBA_FLTb_CONFIG 0xE2
#define FAULT_MASK 0xE3
#define ALERT_MASK 0xDB
#define STATUS_CML 0x7E

#define CLEAR_FAULTS 0x03
#define MFR_WRITE_PROTECT 0xF8

// masks
#define STATUS_BYTE_VIN_UV_FLT_MSK 0x8 // bit 3
#define STATUS_BYTE_FET_OFF_MSK 0x40
#define STATUS_BYTE_STATUS_NONE_OF_THE_ABV_MSK 0x1
#define STATUS_BYTE_BUSY_MSK 0x80 // bit 7, # This bit is set during device initialization, NVM write, EEPROM fetch
#define STATUS_BYTE_CML_ERR_MSK 0x2
#define STATUS_WORD_PGOODB_MSK 0x800        // bit 11, Power Good status
#define STATUS_WORD_INPUT_STATUS_MSK 0x2000
#define STATUS_WORD_OUT_STATUS_MSK 0x8000
#define STATUS_WORD_MFR_STATUS 0x1000
#define STATUS_WORD_UNKNOWN_MSK 0x100

#define STATUS_IN_VIN_UV_WARN_MSK 0x20 // bit 5, VIN Undervoltage warning
#define STATUS_IN_VIN_UV_FLT_MSK 0x10  // bit 4, VIN Undervoltage fault
#define STATUS_IN_VIN_OV_FLT_MSK 0x80 // bit 7, VIN Overvoltage fault
#define STATUS_IN_VIN_OV_WARN_MSK 0x40 // bit 6, VIN Overvoltage warning
#define STATUS_IN_OC_FLT_MSK 0x4

#define STATUS_OUT_VOUT_UV_WARN_MSK 0x20 // bit 5, VOUT Undervoltage warning

#define STATUS_MFR_SPECIFIC 0x80
#define STATUS_MFR_SPECIFIC_EXT_FLT_MSK 0x4

#define STATUS_MFR_SPECIFIC_2 0xF3
#define STATUS_MFR_SPECIFIC_2_SC_FLT_MSK 0x800
#define STATUS_MFR_SPECIFIC_2_OC_DET_MSK 0x400
#define STATUS_MFR_SPECIFIC_2_PGOODB_MSK 0x2000

#define FAULT_MASK_EXT_FLT_MSK 0x400
#define FAULT_MASK_OC_FLT_MSK 0x2
#define FAULT_MASK_SC_FLT_MSK 0x1
#define ALERT_MASK_GLBL_FLT_MSK 0x20
#define ALERT_MASK_UNKNOWN_MSK 0x100
#define ALERT_MASK_PGOODB_MSK 0x80
#define ALERT_MASK_MFR_STATUS_MSK 0x20
#define ALERT_MASK_STATUS_OUT_MSK 0x8
#define ALERT_MASK_STATUS_IN_MSK 0x4

#define STATUS_CML_INV_CMD_MSK 0x80
#define STATUS_CML_INV_PEC 0x20

enum {
    INVALID,
    READ_WRITE_BYTE,
    READ_BYTE,
    SEND_BYTE,
    READ_WORD,
    READ_WRITE_WORD
    // TBD Block read
};

// Define the Efuse struct
typedef struct
{
    uint8_t addr; // TBD move to I2C bus
    // Add members to this struct as necessary
    bool recv;
    uint8_t command_id;
    uint8_t xmit_count;
    uint8_t index;

    uint8_t crc;

    // values
    uint16_t Vin;
    uint16_t Vout;
    uint16_t VinCurr;
    uint16_t vInOvFlt;
    uint16_t vInUvWrn;
    uint16_t vInUvFlt;
    uint16_t vOutPgTh;
    uint16_t vInOvWrn;
    uint16_t vOutUvWrn;
    uint16_t otWarn;
    uint16_t pinOvWrn;
    uint16_t fltMsk;
    uint16_t alrtMsk;
    

    // 8 bit values
    uint8_t op;
    uint8_t vIref;
    uint8_t ocTimer;
    uint8_t retryConfig;
    uint8_t insDly;
    uint8_t mfrWriteProtect;
    uint8_t smbaFltCfg;

    uint8_t recv_op;
    uint8_t recv_vIref;
    uint8_t recv_ocTimer;
    uint8_t recv_retryConfig;
    uint8_t recv_insDly;
    uint8_t recv_mfrWriteProtect;
    uint8_t recv_smbaFltCfg;

    uint16_t recv_pinOvWrn;

    uint16_t vInOvFltRecv;
    uint16_t vInUvFltRecv;
    uint16_t vOutPgThRecv;
    uint16_t recv_vInUvWrn;
    uint16_t recv_vInOvWrn;
    uint16_t recv_vOutUvWrn;
    uint16_t recv_otWarn;
    uint16_t recv_fltMsk;
    uint16_t recv_alrtMsk;

    // read only
    uint16_t statusWord;
    uint8_t statusIn;
    uint8_t statusOut;
    uint8_t statusMfr;
    uint8_t statusCml;
    uint16_t statusMfr2;

    // ensure safe atomic access, enforce alignment
    // 64 bit is safe between 1 reader and writer ..
    alignas(8) volatile double VinJava;
    alignas(8) volatile double VoutJava;
    alignas(8) volatile double VinCurrJava;
    bool empty;
} Efuse;

//bool tps1689_addr_match(I2c_device *, uint8_t val);
//void tps1689_io(I2c_device *, uint8_t value);
