import subprocess
import time
import select
import os
import socket
from pathlib import Path
from config import cfg
#import threading

def verifyCfg(config_dump_path, config_file_path):
    ret = False
    region_file = Path(config_dump_path)
    config_file = Path(config_file_path)   # adjust filename
    
    # Read bytes
    region = region_file.read_bytes()
    config = config_file.read_bytes()
    
    chunk_size = len(config)
        
    # Extract corresponding slices 
    first_half = region[0:chunk_size]
    second_half = region[4096:4096+chunk_size]  # second half starts at 4096
    
    # Compare both halves to config data
    ret = (first_half == config) and (second_half == config)    
    os.remove(config_dump_path)
    return ret

def compare_flash_config(config_file_path, qemu_monitor):
     #dump the flash memory
    qemu_monitor.sendall(b"memsave 0x00048000 0x2000 config_region.bin\n")
    time.sleep(1)
    
    return verifyCfg("config_region.bin", config_file_path)
    #confirm both regions of flash are equal
   #region_file = Path("config_region.bin")
   #config_file = Path(config_file_path)   # adjust filename
   #    
   ## Read bytes
   #region = region_file.read_bytes()
   #config = config_file.read_bytes()
   #
   #chunk_size = len(config)
   #
   ## Extract corresponding slices 
   #first_half = region[0:chunk_size]
   #second_half = region[4096:4096+chunk_size]  # second half starts at 4096
   #
   ## Compare both halves to config data
   #ret = (first_half == config) and (second_half == config)
   #os.remove("config_region.bin")
   #return ret


def verifyEpromCfg(file, cir_sock, config_file_path):
   # config_size = os.path.getsize(config_file_path)
    #dump eeprmo contents to file
    config_dump_path = (file + "_cfg_dump.bin")
    
    #dump entire eprom
    cir_sock.sendall(f"i2c 0 0 dump 0 8192 {config_dump_path}\n".encode("utf-8"))
    time.sleep(1)
    
    return verifyCfg(config_dump_path, config_file_path)

def testValidCfgEeprom(qemu_monitor, debug_uart, cir_sock, cfgloc):
    ret = False
    file = __file__.split('.')[0]
   
    cfg.gen_cfg((file + "_cfg.bin"), pos=1)
    
    time.sleep(1)

    config_file_path = (file + "_cfg.bin")
    
    #print("os dir name: ", config_file_path)
    #load to eprom A
    if cfgloc == 'A':
        cir_sock.sendall(f"i2c 0 0 read 0 {config_file_path}\n".encode("utf-8"))
    else:
        cir_sock.sendall(f"i2c 0 0 read 4096 {config_file_path}\n".encode("utf-8"))
    time.sleep(1)

    #resume qemu
    qemu_monitor.sendall(b"cont\n")

    time.sleep(2)

    # pause qemu
    qemu_monitor.sendall(b"stop\n")
   
    ret = verifyEpromCfg(file, cir_sock, config_file_path)
        
    if ret is True:        
        # Compare both halves to config data
        ret = compare_flash_config(config_file_path, qemu_monitor)

    # remove the config files:
    os.remove(config_file_path)

    #reset the eeprom
    cir_sock.sendall(f"i2c 0 0 reset\n".encode("utf-8"))
    qemu_monitor.sendall(b"system_reset\n")
    return ret
    
import sys
    
def gdb_restore_binary(config_file_path, addr: int):
    script = Path("gdb_commands.gdb")
   #script.write_text(f"""
   #target extended-remote | stdbuf -i0 -o0 -e0 socat - 'UNIX-CONNECT:/tmp/qemu-gdb-socket'
   #restore {config_file_path} binary 0x{addr:x}
   #quit
   #""")
    script.write_text(f"""
    target extended-remote /tmp/qemu-gdb-socket
    restore {config_file_path} binary 0x{addr:x}
    quit
    """)
    subprocess.run(["gdb-multiarch", "-x", str(script)], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    script.unlink(missing_ok=True)  # remove the script afterwards
    
def testValidCfgFlash(qemu_monitor, debug_uart, cir_sock, flshLoc):
    ret = False
    file = __file__.split('.')[0]
   
    cfg.gen_cfg((file + "_cfg.bin"), pos=1)
    
    time.sleep(1)

    config_file_path = (file + "_cfg.bin")

    if flshLoc == 'A':
        gdb_restore_binary(config_file_path, 0x00048000)
    else:
        gdb_restore_binary(config_file_path, 0x00049000)
    
    time.sleep(1)

    #resume qemu
    qemu_monitor.sendall(b"cont\n")

    time.sleep(5)

    # pause qemu
    qemu_monitor.sendall(b"stop\n")
   
    ret = verifyEpromCfg(file, cir_sock, config_file_path)
        
    if ret is True:               
        # Compare both halves to config data
        ret = compare_flash_config(config_file_path, qemu_monitor)

    # remove the config files:
    os.remove(config_file_path)

    #reset the eeprom
    cir_sock.sendall(f"i2c 0 0 reset\n".encode("utf-8"))
    qemu_monitor.sendall(b"system_reset\n")
    return ret
    
def testValidCfgEepromAandBVrsn(qemu_monitor, debug_uart, cir_sock, versionA, versionB, expt):
    ret = False
    file = __file__.split('.')[0]
    
    configA_file_path = (file + "_cfgA.bin")
    configB_file_path = (file + "_cfgB.bin")
    
    #version B major is higher
    cfg.gen_cfg_version(configA_file_path, versionA)
    cfg.gen_cfg_version(configB_file_path, versionB)

    # upload to both locations
    cir_sock.sendall(f"i2c 0 0 read 0 {configA_file_path}\n".encode("utf-8"))
    time.sleep(1)
    cir_sock.sendall(f"i2c 0 0 read 4096 {configB_file_path}\n".encode("utf-8"))
    time.sleep(1)

    #resume qemu
    qemu_monitor.sendall(b"cont\n")

    time.sleep(2)

    # pause qemu
    qemu_monitor.sendall(b"stop\n")
   
    if expt == 'B':
        ret = verifyEpromCfg(file, cir_sock, configB_file_path)
        if ret is True:        
        # Compare both halves to config data
            ret = compare_flash_config(configB_file_path, qemu_monitor)
    else:
        ret = verifyEpromCfg(file, cir_sock, configA_file_path)
        if ret is True:        
        # Compare both halves to config data
            ret = compare_flash_config(configA_file_path, qemu_monitor)
    
    # remove the config files:
    os.remove(configA_file_path)
    os.remove(configB_file_path)

    #reset the eeprom
    cir_sock.sendall(f"i2c 0 0 reset\n".encode("utf-8"))
    qemu_monitor.sendall(b"system_reset\n")
    return ret
    
def testValidCfgFlashAandBVrsn(qemu_monitor, debug_uart, cir_sock, versionA, versionB, expt):
    ret = False
    file = __file__.split('.')[0]
    
    configA_file_path = (file + "_cfgA.bin")
    configB_file_path = (file + "_cfgB.bin")
    
    #version B major is higher
    cfg.gen_cfg_version(configA_file_path, versionA)
    cfg.gen_cfg_version(configB_file_path, versionB)

    # upload to both locations
    gdb_restore_binary(configA_file_path, 0x00048000)
    gdb_restore_binary(configB_file_path, 0x00049000)
    time.sleep(1)

    #resume qemu
    qemu_monitor.sendall(b"cont\n")

    time.sleep(2)

    # pause qemu
    qemu_monitor.sendall(b"stop\n")
   
    if expt == 'B':
        ret = verifyEpromCfg(file, cir_sock, configB_file_path)
        if ret is True:        
        # Compare both halves to config data
            ret = compare_flash_config(configB_file_path, qemu_monitor)
    else:
        ret = verifyEpromCfg(file, cir_sock, configA_file_path)
        if ret is True:        
        # Compare both halves to config data
            ret = compare_flash_config(configA_file_path, qemu_monitor)
    
    # remove the config files:
    os.remove(configA_file_path)
    os.remove(configB_file_path)

    #reset the eeprom
    cir_sock.sendall(f"i2c 0 0 reset\n".encode("utf-8"))
    qemu_monitor.sendall(b"system_reset\n")
    return ret

def testValidCfgEepromA(qemu_monitor, debug_uart, cir_sock):
    return testValidCfgEeprom(qemu_monitor, debug_uart, cir_sock, 'A')
    
def testValidCfgEepromB(qemu_monitor, debug_uart, cir_sock):
    return testValidCfgEeprom(qemu_monitor, debug_uart, cir_sock, 'B')
    
def testValidCfgFlashA(qemu_monitor, debug_uart, cir_sock):
    return testValidCfgFlash(qemu_monitor, debug_uart, cir_sock, 'A')
    
def testValidCfgFlashB(qemu_monitor, debug_uart, cir_sock):
    return testValidCfgFlash(qemu_monitor, debug_uart, cir_sock, 'B')
    
def test(qemu_monitor, debug_uart, cir_sock, f1, f2, f3): # config tests
    
    f1.write("***********testValidCfgEepromA*************\n")
    f2.write("***********testValidCfgEepromA*************\n")
    f3.write("***********testValidCfgEepromA*************\n")
    if not testValidCfgEepromA(qemu_monitor, debug_uart, cir_sock):
        print("\033[91m[testValidCfgEepromA: FAILED]\033[0m")
    else:
        print("\033[92m[testValidCfgEepromA: PASSED]\033[0m")
        
   # return
    
    f1.write("***********testValidCfgEepromB*************\n")
    f2.write("***********testValidCfgEepromB*************\n")
    f3.write("***********testValidCfgEepromB*************\n")
    if not testValidCfgEepromB(qemu_monitor, debug_uart, cir_sock):
        print("\033[91m[testValidCfgEepromB: FAILED]\033[0m")
    else:
        print("\033[92m[testValidCfgEepromB: PASSED]\033[0m")
    
    f1.write("***********testValidCfgFlashA*************\n")
    f2.write("***********testValidCfgFlashA*************\n")
    f3.write("***********testValidCfgFlashA*************\n")
    if not testValidCfgFlashA(qemu_monitor, debug_uart, cir_sock):
       print("\033[91m[testValidCfgFlashA: FAILED]\033[0m")
    else:
       print("\033[92m[testValidCfgFlashA: PASSED]\033[0m")
    
    f1.write("***********testValidCfgFlashB*************\n")
    f2.write("***********testValidCfgFlashB*************\n")
    f3.write("***********testValidCfgFlashB*************\n")
    if not testValidCfgFlashB(qemu_monitor, debug_uart, cir_sock):
        print("\033[91m[testValidCfgFlashB: FAILED]\033[0m")
    else:
        print("\033[92m[testValidCfgFlashB: PASSED]\033[0m")
        
    f1.write("***********testValidCfgEepromAandBVrsnBMajorHigh*************\n")
    f2.write("***********testValidCfgEepromAandBVrsnBMajorHigh*************\n")
    f3.write("***********testValidCfgEepromAandBVrsnBMajorHigh*************\n")
    if not testValidCfgEepromAandBVrsn(qemu_monitor, debug_uart, cir_sock, [0, 0, 1, 0], [0, 0, 0, 1], 'B'):
        print("\033[91m[testValidCfgEepromAandBVrsnBMajorHigh: FAILED]\033[0m")
    else:
        print("\033[92m[testValidCfgEepromAandBVrsnBMajorHigh: PASSED]\033[0m")
        
    f1.write("***********testValidCfgEepromAandBVrsnBMinorHigh*************\n")
    f2.write("***********testValidCfgEepromAandBVrsnBMinorHigh*************\n")
    f3.write("***********testValidCfgEepromAandBVrsnBMinorHigh*************\n")
    if not testValidCfgEepromAandBVrsn(qemu_monitor, debug_uart, cir_sock, [0, 1, 0, 0], [0, 0, 1, 0], 'B'):
        print("\033[91m[testValidCfgEepromAandBVrsnBMinorHigh: FAILED]\033[0m")
    else:
        print("\033[92m[testValidCfgEepromAandBVrsnBMinorHigh: PASSED]\033[0m")
        
    f1.write("***********testValidCfgEepromAandBVrsnBSubMinorHigh*************\n")
    f2.write("***********testValidCfgEepromAandBVrsnBSubMinorHigh*************\n")
    f3.write("***********testValidCfgEepromAandBVrsnBSubMinorHigh*************\n")
    if not testValidCfgEepromAandBVrsn(qemu_monitor, debug_uart, cir_sock, [1, 0, 0, 0], [0, 1, 0, 0], 'B'):
        print("\033[91m[testValidCfgEepromAandBVrsnBSubMinorHigh: FAILED]\033[0m")
    else:
        print("\033[92m[testValidCfgEepromAandBVrsnBSubMinorHigh: PASSED]\033[0m")
        
    f1.write("***********testValidCfgEepromAandBVrsnBRevHigh*************\n")
    f2.write("***********testValidCfgEepromAandBVrsnBRevHigh*************\n")
    f3.write("***********testValidCfgEepromAandBVrsnBRevHigh*************\n")
    if not testValidCfgEepromAandBVrsn(qemu_monitor, debug_uart, cir_sock, [0, 0, 0, 0], [1, 0, 0, 0], 'B'):
        print("\033[91m[testValidCfgEepromAandBVrsnBRevHigh: FAILED]\033[0m")
    else:
        print("\033[92m[testValidCfgEepromAandBVrsnBRevHigh: PASSED]\033[0m")
        
    f1.write("***********testValidCfgEepromAandBVrsnAMajorHigh*************\n")
    f2.write("***********testValidCfgEepromAandBVrsnAMajorHigh*************\n")
    f3.write("***********testValidCfgEepromAandBVrsnAMajorHigh*************\n")
    if not testValidCfgEepromAandBVrsn(qemu_monitor, debug_uart, cir_sock, [0, 0, 0, 1], [0, 0, 1, 0], 'A'):
        print("\033[91m[testValidCfgEepromAandBVrsnAMajorHigh: FAILED]\033[0m")
    else:
        print("\033[92m[testValidCfgEepromAandBVrsnAMajorHigh: PASSED]\033[0m")
        
    f1.write("***********testValidCfgEepromAandBVrsnAMinorHigh*************\n")
    f2.write("***********testValidCfgEepromAandBVrsnAMinorHigh*************\n")
    f3.write("***********testValidCfgEepromAandBVrsnAMinorHigh*************\n")
    if not testValidCfgEepromAandBVrsn(qemu_monitor, debug_uart, cir_sock, [0, 0, 1, 0], [0, 1, 0, 0], 'A'):
        print("\033[91m[testValidCfgEepromAandBVrsnAMinorHigh: FAILED]\033[0m")
    else:
        print("\033[92m[testValidCfgEepromAandBVrsnAMinorHigh: PASSED]\033[0m")
        
    f1.write("***********testValidCfgEepromAandBVrsnASubMinorHigh*************\n")
    f2.write("***********testValidCfgEepromAandBVrsnASubMinorHigh*************\n")
    f3.write("***********testValidCfgEepromAandBVrsnASubMinorHigh*************\n")
    if not testValidCfgEepromAandBVrsn(qemu_monitor, debug_uart, cir_sock, [0, 1, 0, 0], [1, 0, 0, 0], 'A'):
        print("\033[91m[testValidCfgEepromAandBVrsnASubMinorHigh: FAILED]\033[0m")
    else:
        print("\033[92m[testValidCfgEepromAandBVrsnASubMinorHigh: PASSED]\033[0m")
        
    f1.write("***********testValidCfgEepromAandBVrsnARevHigh*************\n")
    f2.write("***********testValidCfgEepromAandBVrsnARevHigh*************\n")
    f3.write("***********testValidCfgEepromAandBVrsnARevHigh*************\n")
    if not testValidCfgEepromAandBVrsn(qemu_monitor, debug_uart, cir_sock, [1, 0, 0, 0], [0, 0, 0, 0], 'A'):
        print("\033[91m[testValidCfgEepromAandBVrsnARevHigh: FAILED]\033[0m")
    else:
        print("\033[92m[testValidCfgEepromAandBVrsnARevHigh: PASSED]\033[0m")
        
    f1.write("***********testValidCfgFlashAandBVrsnBMajorHigh*************\n")
    f2.write("***********testValidCfgFlashAandBVrsnBMajorHigh*************\n")
    f3.write("***********testValidCfgFlashAandBVrsnBMajorHigh*************\n")
    if not testValidCfgFlashAandBVrsn(qemu_monitor, debug_uart, cir_sock, [0, 0, 1, 0], [0, 0, 0, 1], 'B'):
        print("\033[91m[testValidCfgFlashAandBVrsnBMajorHigh: FAILED]\033[0m")
    else:
        print("\033[92m[testValidCfgFlashAandBVrsnBMajorHigh: PASSED]\033[0m")
        
    f1.write("***********testValidCfgFlashAandBVrsnBMinorHigh*************\n")
    f2.write("***********testValidCfgFlashAandBVrsnBMinorHigh*************\n")
    f3.write("***********testValidCfgFlashAandBVrsnBMinorHigh*************\n")
    if not testValidCfgFlashAandBVrsn(qemu_monitor, debug_uart, cir_sock, [0, 1, 0, 0], [0, 0, 1, 0], 'B'):
        print("\033[91m[testValidCfgFlashAandBVrsnBMinorHigh: FAILED]\033[0m")
    else:
        print("\033[92m[testValidCfgFlashAandBVrsnBMinorHigh: PASSED]\033[0m")
        
    f1.write("***********testValidCfgFlashAandBVrsnBSubMinorHigh*************\n")
    f2.write("***********testValidCfgFlashAandBVrsnBSubMinorHigh*************\n")
    f3.write("***********testValidCfgFlashAandBVrsnBSubMinorHigh*************\n")
    if not testValidCfgFlashAandBVrsn(qemu_monitor, debug_uart, cir_sock, [1, 0, 0, 0], [0, 1, 0, 0], 'B'):
        print("\033[91m[testValidCfgFlashAandBVrsnBSubMinorHigh: FAILED]\033[0m")
    else:
        print("\033[92m[testValidCfgFlashAandBVrsnBSubMinorHigh: PASSED]\033[0m")
        
    f1.write("***********testValidCfgFlashAandBVrsnBRevHigh*************\n")
    f2.write("***********testValidCfgFlashAandBVrsnBRevHigh*************\n")
    f3.write("***********testValidCfgFlashAandBVrsnBRevHigh*************\n")
    if not testValidCfgFlashAandBVrsn(qemu_monitor, debug_uart, cir_sock, [0, 0, 0, 0], [1, 0, 0, 0], 'B'):
        print("\033[91m[testValidCfgFlashAandBVrsnBRevHigh: FAILED]\033[0m")
    else:
        print("\033[92m[testValidCfgFlashAandBVrsnBRevHigh: PASSED]\033[0m")
        
    f1.write("***********testValidCfgFlashAandBVrsnAMajorHigh*************\n")
    f2.write("***********testValidCfgFlashAandBVrsnAMajorHigh*************\n")
    f3.write("***********testValidCfgFlashAandBVrsnAMajorHigh*************\n")
    if not testValidCfgFlashAandBVrsn(qemu_monitor, debug_uart, cir_sock, [0, 0, 0, 1], [0, 0, 1, 0], 'A'):
        print("\033[91m[testValidCfgFlashAandBVrsnAMajorHigh: FAILED]\033[0m")
    else:
        print("\033[92m[testValidCfgFlashAandBVrsnAMajorHigh: PASSED]\033[0m")
        
    f1.write("***********testValidCfgFlashAandBVrsnAMinorHigh*************\n")
    f2.write("***********testValidCfgFlashAandBVrsnAMinorHigh*************\n")
    f3.write("***********testValidCfgFlashAandBVrsnAMinorHigh*************\n")
    if not testValidCfgFlashAandBVrsn(qemu_monitor, debug_uart, cir_sock, [0, 0, 1, 0], [0, 1, 0, 0], 'A'):
        print("\033[91m[testValidCfgFlashAandBVrsnAMinorHigh: FAILED]\033[0m")
    else:
        print("\033[92m[testValidCfgFlashAandBVrsnAMinorHigh: PASSED]\033[0m")
        
    f1.write("***********testValidCfgFlashAandBVrsnASubMinorHigh*************\n")
    f2.write("***********testValidCfgFlashAandBVrsnASubMinorHigh*************\n")
    f3.write("***********testValidCfgFlashAandBVrsnASubMinorHigh*************\n")
    if not testValidCfgFlashAandBVrsn(qemu_monitor, debug_uart, cir_sock, [0, 1, 0, 0], [1, 0, 0, 0], 'A'):
        print("\033[91m[testValidCfgFlashAandBVrsnASubMinorHigh: FAILED]\033[0m")
    else:
        print("\033[92m[testValidCfgFlashAandBVrsnASubMinorHigh: PASSED]\033[0m")
        
    f1.write("***********testValidCfgFlashAandBVrsnARevHigh*************\n")
    f2.write("***********testValidCfgFlashAandBVrsnARevHigh*************\n")
    f3.write("***********testValidCfgFlashAandBVrsnARevHigh*************\n")
    if not testValidCfgFlashAandBVrsn(qemu_monitor, debug_uart, cir_sock, [1, 0, 0, 0], [0, 0, 0, 0], 'A'):
        print("\033[91m[testValidCfgFlashAandBVrsnARevHigh: FAILED]\033[0m")
    else:
        print("\033[92m[testValidCfgFlashAandBVrsnARevHigh: PASSED]\033[0m")    
    

    #return True
