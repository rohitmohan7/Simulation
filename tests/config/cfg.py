import struct
import binascii

def gen_cfg(file, pos):
    config_vals = [0xFF] * 8  # 8 bytes # must be min 4 byte aligned for CRC, 8 byte aligned for flash write
    
    #set pos
    config_vals[0] = pos & 0xFF
    
    config = struct.pack(f"<{len(config_vals)}B", *config_vals)

    # Compute CRC over the whole config section
    config_crc = binascii.crc32(config) & 0xFFFFFFFF

    #print("Config CRC:", hex(config_crc))

    config_header_vals = [
        #Signature  #flength          #file crc   #version
        0x47464349, len(config_vals), 0xFFFFFFFF, 0x0,
           #fproperties #fTime  #reserved   #headercrc
        0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0x0
    ]
    config_header_vals[2] = config_crc
    packed_first7 = struct.pack("<7I", *config_header_vals[:7])
    crc = binascii.crc32(packed_first7) & 0xFFFFFFFF
    #print("Hdr CRC:", (hex(crc)))
    config_header_vals[7] = crc

    config_header = struct.pack("<8I", *config_header_vals)

    full_config = config_header + config

    # Write to binary file
    with open(file, "wb") as f:
        f.write(full_config)


def gen_cfg_version(file, version):
    """
    Generate config binary file.
    
    Args:
        file (str): Output file path
        version (list[int]): Four bytes [b0, b1, b2, b3]
    """
    if len(version) != 4:
        raise ValueError("version must be a list of exactly 4 bytes")
    if not all(0 <= b <= 0xFF for b in version):
        raise ValueError("each version element must be a byte (0–255)")

    # Pack version bytes into a 32-bit little-endian integer
    version_val = struct.unpack("<I", bytes(version))[0]

    config_vals = [0xFF] * 8  # must be min 4-byte aligned for CRC, 8-byte aligned for flash write
    config = struct.pack(f"<{len(config_vals)}B", *config_vals)

    # Compute CRC over the whole config section
    config_crc = binascii.crc32(config) & 0xFFFFFFFF

    config_header_vals = [
        0x47464349,     # Signature
        len(config_vals),   # flength
        config_crc,     # file crc
        version_val,    # version (from arg)
        0xFFFFFFFF,     # fproperties
        0xFFFFFFFF,     # fTime
        0xFFFFFFFF,     # reserved
        0x0             # headercrc (placeholder)
    ]

    packed_first7 = struct.pack("<7I", *config_header_vals[:7])
    crc = binascii.crc32(packed_first7) & 0xFFFFFFFF
    config_header_vals[7] = crc

    config_header = struct.pack("<8I", *config_header_vals)
    full_config = config_header + config

    with open(file, "wb") as f:
        f.write(full_config)
