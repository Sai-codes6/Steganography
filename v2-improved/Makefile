# Makefile for the improved version of the Image Steganography project.
# Builds the encoder/decoder into a single executable named "stego".
#
# The improved build is compiled with -Wall -Wextra and is expected to
# produce no warnings at all.

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11
TARGET  = stego
OBJS    = main.o encode.o decode.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET)

main.o: main.c encode.h decode.h types.h common.h
	$(CC) $(CFLAGS) -c main.c

encode.o: encode.c encode.h types.h common.h
	$(CC) $(CFLAGS) -c encode.c

decode.o: decode.c decode.h types.h common.h
	$(CC) $(CFLAGS) -c decode.c

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
