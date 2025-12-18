## Install WSL linux (Ubuntu) for Windows

#In cmd prompt/poweshell Install Ubuntu:
PMM\trunk\source\Simulation>wsl --install -d Ubuntu-24.04
Downloading: Ubuntu 24.04 LTS
Installing: Ubuntu 24.04 LTS
Distribution successfully installed. It can be launched via 'wsl.exe -d Ubuntu-24.04'

#start Ubuntu and set user/password
PMM\trunk\source\Simulation>wsl -d Ubuntu-24.04
Provisioning the new WSL instance Ubuntu-24.04
This might take a while...
Create a default Unix user account: rohitm
New password:
Retype new password:

## Unzip K22F Emulator
Unzip 'PMM\trunk\source\Simulation\mk22fqemu.zip' to 'PMM\trunk\source\Simulation\mk22fqemu'

## Build K22F Emulator (OPTIONAL ONLY NEED TO DO IF EMULATOR CODE IS CHANGED)

#Install Dependencies:
sudo apt update
sudo apt install -y git python3 python3-pip ninja-build build-essential \
  pkg-config libglib2.0-dev libpixman-1-dev libfdt-dev zlib1g-dev \
  libusb-1.0-0-dev libsdl2-dev
  
#cd inside emulator build directory and configure and build it   
PMM/trunk/source/Simulation/mk22fqemu/build$ ../configure --target-list=arm-softmmu
PMM/trunk/source/Simulation/mk22fqemu/build$ make -j$(nproc)

## Circuit simulator

#Install JDK 8
PMM/trunk/source/Simulation/circuitsimulator$ chmod +x installjdk.sh
PMM/trunk/source/Simulation/circuitsimulator$ ./installjdk.sh

#Build circuit simulator backend (DO IT ONCE AND AFTER ONLY NEED TO DO IF BACKEND CODE IS CHANGED)
PMM/trunk/source/Simulation/circuitsimulator/src/backend$ make linux
gcc -shared -fPIC -o ../libbackend.so backend.c i2c.c i2c_bus.c i2c_device.c spi.c gpio.c spiflash.c w25q128jv.c backend_io.c tps1689.c eprom.c tca6408a.c -I. -I/usr/lib/jvm/jdk1.8.0_441/include -I/usr/lib/jvm/jdk1.8.0_441/include/linux -L/usr/lib/jvm/jdk1.8.0_441/jre/lib/amd64/server -ljvm

#Build circuit simulator (OPTIONAL ONLY NEED TO DO IF CIRCUIT SIM CODE IS CHANGED)
PMM/trunk/source/Simulation/circuitsimulator/src$ javac *.java
PMM/trunk/source/Simulation/circuitsimulator/src$ jar cfm circuit.jar Manifest.txt *.class *.txt circuits/

## Combine Binary with Bootloader (NEED TO RUN EVERY TIME SOURCE IS BUILT)
PMM/trunk/source/Simulation$ python3 PMMBinCombine.py
Config CRC: 0x2144df1c
Hdr CRC: 0xc00e2abf
Wrote combined.bin (340980 bytes)

## Run tests and get coverage

#install ARM toolchain
sudo apt install gcc-arm-none-eabi binutils-arm-none-eabi

#install lcov
sudo apt install lcov -y

#install gdb
sudo apt install gdb-multiarch

#run the test
PMM/trunk/source/Simulation/tests$ python3 runtests.py
