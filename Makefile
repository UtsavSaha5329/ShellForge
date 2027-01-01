CC = gcc
CFLAGS = -Wall -Wextra -g
TARGET = shellforge
SOURCE = shellforge.c

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) $(SOURCE) -o $(TARGET)

clean:
	rm -f $(TARGET) *.o

.PHONY: all clean
