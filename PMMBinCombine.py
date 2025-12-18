# combine_k22f.py
import struct, sys, os
import binascii   # <-- this was missing

BL_BASE   = 0x00000000
META_ADDR = 0x00007000
APP_BASE  = 0x00008000
MAINT_BASE = 0x00050000   # <--- new address for maint image
CONFG_HEADER_BASE = 0x00048000
CONFIG_BASE = CONFG_HEADER_BASE + 32

# input files
#BOOT_FN  = "FRDM_K22F_bootloader_debug.bin"   # or convert from ELF first with objcopy
BOOT_FN  = "../bootloader/FRDM_K22F/debug/FRDM_K22F_bootloader_debug.bin"
#APP_FN   = "/home/rohitm/magnetometer1.bin"
APP_FN   = "../flight/debug/flight1.bin"
MAINT_FN = "../maintenance/debug/bms_maint1.bin"   # <--- new maint image

# read inputs
boot  = open(BOOT_FN,  "rb").read()
app   = open(APP_FN,   "rb").read()
maint = open(MAINT_FN, "rb").read()        # <--- new

# 8 little-endian 32-bit words (Cortex-M is little-endian)
meta_vals = [
    0x4D434941, 0x00008000, 0x00006A64, 0x819E808D,
    0xFFFFFFFF, 0xFFFFFFFF, 0x00000001, 0x8FB3008F
]
meta = struct.pack("<8I", *meta_vals)


#Alternate:
# Values you want to store
#val1 = 0x12
#valx = [0x34, 0x56]
#val2 = 0x789A
#val3 = 0xBCDEF012
#
## Struct format:
## <   → little-endian
## B   → uint8_t
## 2B  → 2 × uint8_t
## H   → uint16_t
## I   → uint32_t
#config_fmt = "<B2BHI"
#
#config = struct.pack(config_fmt, val1, *valx, val2, val3)

config_vals = [0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF] # must be min 4 byte aligned for CRC, 8 byte aligned for flash write
config = struct.pack(f"<{len(config_vals)}B", *config_vals)

# Compute CRC over the whole config section
config_crc = binascii.crc32(config) & 0xFFFFFFFF

print("Config CRC:", hex(config_crc))

config_header_vals = [
    #Signature  #flength          #file crc   #version
    0x47464349, len(config_vals), 0xFFFFFFFF, 0x0,
       #fproperties #fTime  #reserved   #headercrc
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0
]
config_header_vals[2] = config_crc
packed_first7 = struct.pack("<7I", *config_header_vals[:7])
crc = binascii.crc32(packed_first7) & 0xFFFFFFFF
print("Hdr CRC:", (hex(crc)))
config_header_vals[7] = crc

config_header = struct.pack("<8I", *config_header_vals)

full_config = config_header + config

# Write to binary file
#with open("config.bin", "wb") as f:
#    f.write(full_config)

#os.chmod("config.bin", 0o777)

# compute final size (pad with 0xFF)
end_addr = max(
    BL_BASE   + len(boot),
    META_ADDR + len(meta),
    APP_BASE  + len(app),
    MAINT_BASE + len(maint)   # <--- include maint
)
image = bytearray([0xFF]) * end_addr

# place pieces
image[BL_BASE:BL_BASE+len(boot)] = boot
image[META_ADDR:META_ADDR+len(meta)] = meta            # 0x7000..0x701F
# 0x7020..0x7FFF already 0xFF
image[APP_BASE:APP_BASE+len(app)] = app
#image[CONFG_HEADER_BASE:CONFG_HEADER_BASE+len(config_header)] = config_header
#image[CONFIG_BASE:CONFIG_BASE+len(config)] = config
image[MAINT_BASE:MAINT_BASE+len(maint)] = maint        # <--- place maint

open("pmmcombined.bin","wb").write(image)
print("Wrote combined.bin ({} bytes)".format(len(image)))
