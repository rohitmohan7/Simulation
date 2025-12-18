#include "w25q128jv.h"
#include <stdio.h> // printf
#include <stdlib.h> // exit
#include <string.h> // memset

#define SPI0_BUSY_MASK (0x01U)
#define SPI0_WEL_MASK (0x02U)

void w25_page_program_commit(w25q_t *f) {
//    f->busy_ticks = tpp_TYP /*+ (uint64_t)(rand() % (int)(tpp_MAX - tpp_TYP + 1))*/;
    f->busy_ticks = 1;
    // set busy status 
    f->sr1 |= SPI0_BUSY_MASK;
    f->st = S_PAGE_PROGRAM_COMMIT;
}

void w25_sector_erase_commit(w25q_t *f) {
    //f->busy_ticks = tSE_TYP /*+ (uint64_t)(rand() % (int)(tSE_MAX - tSE_TYP + 1))*/;
    f->busy_ticks = 1; // todo debug time .. 
    // set busy status 
    f->sr1 |= SPI0_BUSY_MASK;
    f->st = S_SECTOR_ERASE_COMMIT;
}

void cs_reset(w25q_t *f) {
    f->asserted = false;
    f->cur_cmd = 0;
    f->jdec_ix = 0;
    f->unique_id_ix = 0;
    f->addr_ix = 0;
    //f->addr_buf = 0;
    f->page_ix = 0;

    switch (f->st) {
        case S_PAGE_PROGRAM:
            return w25_page_program_commit(f);
        case S_SECTOR_ERASE:
            return w25_sector_erase_commit(f);
        case S_PAGE_PROGRAM_COMMIT:
        case S_SECTOR_ERASE_COMMIT:
            break;
        case S_RELEASE_POWER_DOWN:
            //f->busy_ticks = tRES1_MAX;
            f->busy_ticks = 1;
        default:
            f->addr_buf = 0;
            break;
    }
}

void w25q_cs_low(void *f_v) {
    w25q_t *f = f_v;
    f->asserted = true;

    if (f->st == S_RELEASE_POWER_DOWN) {
        /* The /CS pin must remain high during the tRES1 time
            duration */
        f->st = S_POWER_DOWN;
        f->busy_ticks = 0;
    }
}

void w25q_cs_high(void *f_v) {
    w25q_t *f = (w25q_t *) f_v;
    
    if (f->asserted) {
        cs_reset(f);
    }
}

void w25q_init(void * f_v) {
    w25q_t *f = (w25q_t *) f_v;
    memset(f->mem, 0xFF, W25Q_SIZE_BYTES);
    f->st = S_CHIP_IDLE;
    cs_reset(f);

    f->sr1 = 0;
    f->sr2 = 0;

    // static values
    f->mf_id = 0xef;
    f->mem_type = 0x40;
    f->mem_cap = 0x17;
    f->unique_id[0] = 0xa;
    f->unique_id[1] = 0xb;
    f->unique_id[2] = 0xc;
    f->unique_id[3] = 0xd;
    f->unique_id[4] = 0xe;
    f->unique_id[6] = 0x1;
    f->unique_id[7] = 0x2;
}

bool w25_cmd_check (w25q_t *f) {
    switch (f->st) {
        case S_POWER_DOWN:
            return (f->cur_cmd == SPI_FLASH_CMD_RELEASE_POWER_DOWN);
        case S_CHIP_ERASE:
        case S_PAGE_PROGRAM:
        case S_PAGE_PROGRAM_COMMIT:
        case S_SECTOR_ERASE:
        case S_SECTOR_ERASE_COMMIT:
            return (f->cur_cmd == SPI_FLASH_CMD_READ_STATUS1 || 
                        f->cur_cmd == SPI_FLASH_CMD_READ_STATUS2);
        default:
            return true;
    }
}

bool w25q_jdec_id(w25q_t *f, uint8_t* miso) {
    if (!w25_cmd_check(f)) {
        *miso = 0xFF;
        return true;
    }

    switch (f->jdec_ix) {
        case 0: // manifacturing id
            *miso = f->mf_id;
            f->jdec_ix++;
            break;
        case 1:
            *miso = f->mem_type;
            f->jdec_ix++;
            break;
        case 2:
            *miso = f->mem_cap;
            f->jdec_ix++;
            break;
        default:
            printf("Unknown w25 jdec idx: %d!\n", f->unique_id_ix);
            exit(1);
    }
    return true;
}

bool w25q_unique_id(w25q_t *f, uint8_t* miso) {
    *miso = 0xFF;
    if (!w25_cmd_check(f)) {
        return true;
    }

    switch (f->unique_id_ix)
    {
    case 0:
    case 1:
    case 2:
    case 3:
        f->unique_id_ix++;
        break;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
        *miso = f->unique_id[f->unique_id_ix - 4];
        f->unique_id_ix++;
        break;
    default:
        printf("Unknown w25 unique idx: %d!\n", f->unique_id_ix);
        exit(1);
    }
    return true;
}

bool w25_read(w25q_t *f, uint8_t mosi, uint8_t *miso) {
    *miso = 0xFF;

    if (!w25_cmd_check(f)) { // ignore
        return true;
    }
    
    switch (f->addr_ix) {
        case 0:
        case 1:
        case 2:
            // Collect 3-byte address
            f->addr_buf = (f->addr_buf << 8) | mosi;
            f->addr_ix++;
            break;
        default:
            if (f->addr_buf >= W25Q_SIZE_BYTES) {
                printf("w25 trying to read beyond flash mem!\n");
                exit(1);
            }
            *miso = f->mem[f->addr_buf];
            f->addr_buf++;
            break;
    }
    return true;
}

bool w25_sector_erase(w25q_t *f, uint8_t mosi, uint8_t *miso) {
    *miso = 0xFF; // flash doesn’t output data during PP
    if (!w25_cmd_check(f) || !(f->sr1 & SPI0_WEL_MASK)) { // ignore
        return true;
    }
    
    switch (f->addr_ix) {
        case 0:
        case 1:
        case 2:
            // Collect 3-byte address
            f->addr_buf = (f->addr_buf << 8) | mosi;
            f->addr_ix++;
            if (f->addr_ix == 3) {
                if (f->addr_buf + W25Q_PAGE_SIZE > W25Q_SECTOR_SIZE) {
                    printf("w25 trying to erase sector beyond flash mem!\n");
                    exit(1);
                }

                f->st = S_SECTOR_ERASE;
            }
            break;
        default:
            /*  
                The /CS pin must be driven high after the eighth bit of the last byte has been latched. If this is not done the
                Sector Erase instruction will not be executed
            */
            f->st = S_CHIP_IDLE;
            break;
    }
    return true;
}

bool w25_page_program(w25q_t *f, uint8_t mosi, uint8_t *miso)
{
    *miso = 0xFF; // flash doesn’t output data during PP
    
    switch (f->addr_ix) {
        case 0:
        case 1:
        case 2:

            if (!w25_cmd_check(f) || !(f->sr1 & SPI0_WEL_MASK)) { // ignore
                return true;
            }

            // Collect 3-byte address
            f->addr_buf = (f->addr_buf << 8) | mosi;
            f->addr_ix++;
            

            if (f->addr_ix == 3) {
                uint32_t page_base = f->addr_buf & ~(W25Q_PAGE_SIZE - 1);

                if (page_base + W25Q_PAGE_SIZE > W25Q_SIZE_BYTES) {
                    printf("w25 trying to write beyond flash mem!\n");
                    exit(1);
                }

                f->page_ix = f->addr_buf & (W25Q_PAGE_SIZE - 1);   // offset inside page

                // Load page into buffer once at first byte
                memcpy(f->page_buf, &f->mem[page_base], W25Q_PAGE_SIZE);
            }

            break;
        default:
            f->page_buf[f->page_ix] &= mosi;
            f->page_ix++;
            f->st = S_PAGE_PROGRAM; // atleast one byte needs to be written to
            break;
    }
    return true;
}

void w25q_tick(void *f_v, uint64_t nano_ticks) {
    w25q_t *f = (w25q_t *) f_v;
    if (f->busy_ticks == 0) {
        return;
    }
    if (f->busy_ticks > nano_ticks) {
        f->busy_ticks -= nano_ticks;
    } else {
        f->busy_ticks = 0;
    }
    
    if (f->busy_ticks == 0) {
        switch (f->st) {
            case S_CHIP_ERASE:
                memset(f->mem, 0xFF, W25Q_SIZE_BYTES);
                break;
            case S_PAGE_PROGRAM_COMMIT:
                uint32_t page_base = f->addr_buf & ~(W25Q_PAGE_SIZE - 1);
                memcpy(&f->mem[page_base], f->page_buf, W25Q_PAGE_SIZE);
                f->addr_buf = 0; // TODO should not need to reset addr buff
                break;
            case S_SECTOR_ERASE_COMMIT:
                memset(f->mem + f->addr_buf, 0xFF, W25Q_SECTOR_SIZE);
                break;
            default:
                break;
        }
        f->sr1 &= ~SPI0_BUSY_MASK; // unset busy
        f->sr1 &= ~SPI0_WEL_MASK;
        f->st = S_CHIP_IDLE;
    }
}

bool w25_chip_erase(w25q_t *f)
{
    if (!w25_cmd_check(f) || !(f->sr1 & SPI0_WEL_MASK)) {
        return true;
    }

    /* TODO 
        The Chip Erase instruction will not be executed if any memory region is
        protected by the Block Protect (CMP, SEC, TB, BP2, BP1, and BP0) bits or the Individual Block/Sector
        Locks
    */

    // set busy 
    //f->busy_ticks = tCE_TYP /*+ (uint64_t)(rand() % (int)(tCE_MAX - tCE_TYP + 1))*/; // should we not include time for the memset?
    f->busy_ticks = 1;

    // set busy status 
    f->sr1 |= SPI0_BUSY_MASK;
    f->st = S_CHIP_ERASE;
    return true;
}

bool w25_write_enable(w25q_t *f) {
    /*
    The Write Enable instruction (Figure 5) sets the Write Enable Latch (WEL) bit in the Status Register to a
        1. The WEL bit must be set prior to every Page Program, Quad Page Program, Sector Erase, Block
        Erase, Chip Erase, Write Status Register and Erase/Program Security Registers instruction
    */
    /*
    Write Enable Latch (WEL) is a read only bit in the status register (S1) that is set to 1 after executing a
    Write Enable Instruction. The WEL status bit is cleared to 0 when the device is write disabled. A write
    disable state occurs upon power-up or after any of the following instructions: Write Disable, Page
    Program, Quad Page Program, Sector Erase, Block Erase, Chip Erase, Write Status Register, Erase
    Security Register and Program Security Register.
    */
    if (w25_cmd_check(f)) {
        f->sr1 |= SPI0_WEL_MASK;
    }
    return true;
}

bool w25_power_down(w25q_t *f, uint8_t* miso) {
    if (miso == NULL) {
        if (!w25_cmd_check(f)) {
            return true;
        }
        f->st = S_POWER_DOWN; // TODO tDP? 3 micro seconds maybe can be ignored ..
    } else {
        *miso = 0xFF;
        /*
            The /CS pin must be driven high after the eighth bit has been latched. If this is not done the Power-down
            instruction will not be executed
        */
        if (f->st == S_POWER_DOWN) {
            f->st = S_CHIP_IDLE;
        }
    }
    return true;
}

bool w25_realease_power_down(w25q_t * f) {
    if (!w25_cmd_check(f)) {
        return true;
    }
    if (f->st == S_POWER_DOWN) {
        f->st = S_RELEASE_POWER_DOWN;
    }
    return true;
}

bool w25q_io(void *f_v, uint8_t mosi, uint8_t* miso)
{
    w25q_t *f = (w25q_t *) f_v;
    
    if (!f->asserted) { // not asserted do nothing ...
        return false;
    }

    if (f->cur_cmd == 0) {
        *miso = 0xFF;
        f->cur_cmd = mosi;

        switch (f->cur_cmd) {
            case SPI_FLASH_CMD_ENABLE_RESET:
            case SPI_FLASH_CMD_RESET:
                break;
            case SPI_FLASH_CMD_WRITE_EN:
                return w25_write_enable(f);
            case SPI_FLASH_CMD_CHIP_ERASE: // single command
                return w25_chip_erase(f);
            case SPI_FLASH_CMD_POWER_DOWN:
                return w25_power_down(f, NULL);
            case SPI_FLASH_CMD_RELEASE_POWER_DOWN:
                return w25_realease_power_down(f); // TBD incomplete
            default:
                break;
        }
        return true;
    }

    switch (f->cur_cmd) {
        case SPI_FLASH_CMD_READ_STATUS1:
            *miso = f->sr1;
            return true;
        case SPI_FLASH_CMD_READ_STATUS2:
            *miso = f->sr2;
            return true;
        case SPI_FLASH_CMD_JEDEC_ID:
            return w25q_jdec_id(f, miso);
        case SPI_FLASH_CMD_UNIQUE_ID:
            return w25q_unique_id(f, miso);
        case SPI_FLASH_CMD_PAGE_PROGRAM:
            return w25_page_program(f, mosi, miso);
        case SPI_FLASH_CMD_READ:
            return w25_read(f, mosi, miso);
        case SPI_FLASH_CMD_SECTOR_ERASE:
            return w25_sector_erase(f, mosi, miso);
        case SPI_FLASH_CMD_POWER_DOWN:
            return w25_power_down(f, miso);
        default:
            printf("Unknown SPI flash command: %d!\n", f->cur_cmd);
            exit(1);
    }
}

void send_fmt(SOCKET s, const char *fmt, ...);

void w25q_backend_io(void *f_v, SOCKET client, char *tokens[], int argc) {
    if (argc < 4) {
        send_fmt(client, "ERR usage: spi <port_index> <device_index> <command> ...");
        return;
    }

    char *endptr;
    long addr;
    w25q_t *f = (w25q_t *) f_v;

    if (strcmp(tokens[3], "dump") == 0) {
        if (argc < 7) {
            send_fmt(client, "ERR usage: spi <port_index> <device_index> dump <addr> <size> <filepath>");
            return;
        }

        addr = strtol(tokens[4], &endptr, 0);
        if (*endptr != '\0' || addr < 0 || addr >= W25Q_SIZE_BYTES) {
            send_fmt(client, "ERR invalid addr: %s (max 0x%lx)", tokens[4], (long)W25Q_SIZE_BYTES - 1);
            return;
        }

        long size = strtol(tokens[5], &endptr, 0);
        if (*endptr != '\0' || size < 1 || addr > W25Q_SIZE_BYTES - size) {
            send_fmt(client, "ERR invalid size or addr+size out of range: addr=0x%lx, size=%ld, max=0x%lx",
                     addr, size, (long)W25Q_SIZE_BYTES);
            return;
        }

        const char *filepath = tokens[6];
        FILE *fp = fopen(filepath, "wb");
        if (!fp) {
            send_fmt(client, "ERR failed to open file for writing: %s", filepath);
            return;
        }

        size_t written = fwrite(f->mem + addr, 1, (size_t)size, fp);
        fclose(fp);

        if (written != (size_t)size) {
            send_fmt(client, "ERR failed to write full dump, wrote %zu/%ld bytes", written, size);
            return;
        }

        send_fmt(client, "OK w25 dumped %ld bytes from 0x%lx to %s", size, addr, filepath);

    } else if (strcmp(tokens[3], "read") == 0) {
        if (argc < 6) {
            send_fmt(client, "ERR usage: spi <port_index> <device_index> read <addr> <filepath>");
            return;
        }

        addr = strtol(tokens[4], &endptr, 0);
        if (*endptr != '\0' || addr < 0 || addr >= W25Q_SIZE_BYTES) {
            send_fmt(client, "ERR invalid addr: %s (max 0x%lx)", tokens[4], (long)W25Q_SIZE_BYTES - 1);
            return;
        }

        const char *filepath = tokens[5];
        FILE *fp = fopen(filepath, "rb");
        if (!fp) {
            send_fmt(client, "ERR failed to open file for reading: %s", filepath);
            return;
        }

        // Calculate maximum bytes we can read into memory
        size_t max_size = W25Q_SIZE_BYTES - addr;
        size_t bytes_read = fread(f->mem + addr, 1, max_size, fp);
        fclose(fp);

        if (bytes_read == max_size && !feof(fp)) {
            send_fmt(client, "ERR file too large to fit in memory: max %zu bytes at 0x%lx", max_size, addr);
            return;
        }

        send_fmt(client, "OK w25 loaded %zu bytes from %s to 0x%lx", bytes_read, filepath, addr);

    } else {
        send_fmt(client, "ERR unrecognized command for w25 SPI flash!");
    }
}
