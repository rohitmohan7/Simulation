# Source files (library sources)
SRC := backend.c i2c.c i2c_bus.c i2c_device.c spi.c gpio.c spiflash.c \
       w25q128jv.c backend_io.c tps1689.c eprom.c tca6408a.c

# App source
APP_SRC := main.c

# Default target
all:
	@echo "Please run 'make linux', 'make linux_app', 'make linux_all' or 'make windows'"

# -------------------------
# Linux build (.so)
# -------------------------
linux: CC      := gcc
linux: JAVA_HOME ?= /usr/lib/jvm/java-8-openjdk-amd64
linux: CFLAGS  := -I. -I$(JAVA_HOME)/include -I$(JAVA_HOME)/include/linux
linux: LDFLAGS := -L$(JAVA_HOME)/jre/lib/amd64/server -ljvm -lm
linux: OUT     := ../libbackend.so
linux: $(SRC)
	$(CC) -shared -fPIC -o $(OUT) $(SRC) $(CFLAGS) $(LDFLAGS)

# -------------------------
# Linux app/exe build
# -------------------------
linux_app: CC      := gcc
linux_app: JAVA_HOME ?= /usr/lib/jvm/java-8-openjdk-amd64
linux_app: CFLAGS  := -I. -I$(JAVA_HOME)/include -I$(JAVA_HOME)/include/linux -DIS_PROC
linux_app: LDFLAGS := -L$(JAVA_HOME)/jre/lib/amd64/server -ljvm -lm
linux_app: OUT     := ../backend_app
linux_app: $(APP_SRC) $(SRC)
	$(CC) -o $(OUT) $(APP_SRC) $(SRC) $(CFLAGS) $(LDFLAGS)

# Build both on Linux
linux_all: linux linux_app

# -------------------------
# Windows build (.dll) using MinGW cross-compiler
# -------------------------
windows: CC      := x86_64-w64-mingw32-gcc
windows: JAVA_HOME ?= "/mnt/c/Program Files/Java/jdk-1.8"
windows: CFLAGS  := -I. -I$(JAVA_HOME)/include -I$(JAVA_HOME)/include/win32
windows: LDFLAGS := -L$(JAVA_HOME)/lib -ljvm -lws2_32
windows: OUT     := ../backend.dll
windows: $(SRC)
	$(CC) -shared -o $(OUT) $(SRC) $(CFLAGS) $(LDFLAGS)

# Clean target
clean:
	rm -f ../libbackend.so ../backend.dll ../backend_app
