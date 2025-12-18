build: x86_64-w64-mingw32-gcc backend.c -o backend.exe -lws2_32

QEMU: ./qemu-system-arm -M mk22f -nographic -kernel ~/SDK_25_03_00_FRDM-K22F/boards/frdmk22f/driver_examples/i2c/interrupt_b2b_transfer/master/armgcc/release/i2c_interrupt_b2b_transfer_master.bin -serial null -serial mon:stdio -serial null -serial null -serial null -serial null -serial tcp:127.0.0.1:4444,server -serial tcp:127.0.0.1:4445,server

install gcc migwin: 
sudo apt update
sudo apt install gcc-mingw-w64


export JAVA_HOME="/mnt/c/Program Files (x86)/Java/jdk-1.8"
export JAVA_HOME="/mnt/c/Program Files/Java/jdk-1.8"
DLL: x86_64-w64-mingw32-gcc -shared -o backend.dll backend.c -lws2_32

x86_64-w64-mingw32-gcc -shared -o ../backend.dll backend.c -I"$JAVA_HOME/include" -I"$JAVA_HOME/include/win32" -L"$JAVA_HOME/lib" -ljvm -lws2_32

linux:
java -Djava.library.path=. -jar circuit.jar

lcov install:
sudo apt install lcov -y
