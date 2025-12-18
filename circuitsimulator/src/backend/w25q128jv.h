#include <stdatomic.h>
#include <stdint.h>
#include <stdbool.h>
#ifdef _WIN32
#include <winsock2.h>
#else
typedef int SOCKET;    // On Linux, socket descriptors are ints
#endif
#define W25Q_SIZE_BYTES   (16u * 1024u * 1024u)   // 16 MiB

#define W25Q_PAGE_SIZE    256u
#define W25Q_SECTOR_SIZE  (4u * 1024u)

// Enum for spiFlash commands
enum SPI_FLASH_CMD_ENUM
{
    SPI_FLASH_CMD_WRITE_EN = 0x06,      /* Done */
    SPI_FLASH_CMD_READ_STATUS1 = 0x05, /* Done */
    SPI_FLASH_CMD_READ_STATUS2 = 0x35, /* Done */
    SPI_FLASH_CMD_PAGE_PROGRAM = 0x02, /* Done */
    SPI_FLASH_CMD_SECTOR_ERASE = 0x20, /* Done */
    SPI_FLASH_CMD_32K_BLOCK_ERASE = 0x52,
    SPI_FLASH_CMD_64K_BLOCK_ERASE = 0xD8,
    SPI_FLASH_CMD_CHIP_ERASE = 0x60, /* Done */
    SPI_FLASH_CMD_RESUME = 0x7A,
    SPI_FLASH_CMD_POWER_DOWN = 0xB9, /* Done*/
    SPI_FLASH_CMD_RELEASE_POWER_DOWN = 0xAB, /* Done */
    SPI_FLASH_CMD_JEDEC_ID = 0x9F, /* Done */
    SPI_FLASH_CMD_READ = 0x03, /* Done */
    SPI_FLASH_CMD_ENABLE_RESET = 0x66,
    SPI_FLASH_CMD_RESET = 0x99,
    SPI_FLASH_CMD_UNIQUE_ID = 0x4B /* Done */
};

typedef enum {
    S_CHIP_IDLE,
    S_CHIP_ERASE,
    S_PAGE_PROGRAM,
    S_PAGE_PROGRAM_COMMIT,
    S_SECTOR_ERASE,
    S_SECTOR_ERASE_COMMIT,
    S_POWER_DOWN,
    S_RELEASE_POWER_DOWN
#if 0
    S_IDLE,
    S_ADDR,          // collecting 3 address bytes
    S_DUMMY,         // dummy cycles (fast read)
    S_READ_STREAM,
    S_PP_STREAM,     // page program data until CS high
    S_IGNORE_STREAM  // for commands we don't model fully
#endif
} spi_state_t;

#define tCE_TYP 40000000000ULL   // 40 seconds in nanoseconds
#define tCE_MAX 200000000000ULL  // 200 seconds in nanoseconds

#define tpp_TYP 400000ULL   // 0.4 milliseconds in nanoseconds
#define tpp_MAX 3000000ULL  // 200 seconds in nanoseconds

#define tSE_TYP 45000000ULL // 45 milliseconds in nanoseconds
#define tSE_MAX 400000000ULL // 400 ms in nano

typedef struct {
    // Backing store
    uint8_t page_buf[W25Q_PAGE_SIZE];
    uint8_t  mem[W25Q_SIZE_BYTES];
    bool asserted;

    // Registers / latches
    uint8_t  sr1;         // Status Register 1
    uint8_t  sr2;         // Status Register 2
    uint8_t  wel;         // mirror of SR1.WEL (easier during ops)
    uint64_t busy_ticks;  // decremented via w25q_tick(); BUSY while >0, nano seconds

    // Current transaction
    uint8_t  cur_cmd;
    spi_state_t st;

    // jdec
    uint8_t  jdec_ix;
    uint8_t  mf_id;
    uint8_t  mem_type;
    uint8_t  mem_cap;

    // unique id
    uint8_t unique_id_ix;
    uint8_t unique_id[8];

  //  uint8_t  addr_bytes[3];
    uint32_t addr_buf;
    uint8_t  addr_ix;
    uint8_t page_ix;
    //  uint32_t addr;        // 24-bit effective address
    // uint32_t bytes_in_page; // for page boundary behavior in PP

    // Read stream position
    uint32_t read_pos;
} w25q_t;

void w25q_cs_low(void *f_v);
void w25q_cs_high(void *f_v);
void w25q_init(void * f_v);
bool w25q_io(void *f_v, uint8_t mosi, uint8_t* miso);
void w25q_tick(void *f_v, uint64_t nano_ticks);
void w25q_backend_io(void *f_v, SOCKET client, char *tokens[], int argc);
