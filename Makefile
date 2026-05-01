# Compiler settings
CC = gcc

# Optimization Flags:
# -O3: Maximum optimization
# -march=native: Optimizes for your specific CPU architecture
# -flto: Link-Time Optimization for better performance
# -pthread: Enables multi-threading support
# -s: Strips symbols to make the binary size smaller
CFLAGS = -O3 -march=native -flto -pthread -fno-plt -s

# Target binary name
TARGET = scanner

# Source file path (Since your file is in the src folder)
SRC = src/scanner.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) 

clean:
	rm -f $(TARGET)