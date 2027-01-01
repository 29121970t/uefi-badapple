TARGET = compressor
SRCS = $(wildcard *.c)
CFLAGS = -pedantic -Wall -Wextra -Werror -O3

all:
	$(CC) $(CFLAGS) $(SRCS) -lturbojpeg -lz -o $(TARGET)
clean:
	-rm $(TARGET)