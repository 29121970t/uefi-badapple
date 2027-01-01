# define which architecture you're targeting
ARCH = x86_64
# define your target file here
TARGET = player.efi
#define your sources here
SRCS = $(wildcard src/*.c)
# define your default compiler flags
CFLAGS = -pedantic -Wall -Wextra -Werror -std=c23 -O3 -I../../lib
#

LDFLAGS = ../../lib/zlib/libz.a


# leave the hard work and all the rest to posix-uefi
# set this if you want GNU gcc + ld + objcopy instead of LLVM Clang + Lld
#USE_GCC = 1

all: ../../lib/zlib/libz.a

../../lib/zlib/libz.a:
	$(MAKE) -C ../../lib/zlib libz.a

clean:
	-rm *.o
	-rm *.efi
	-rm *.bin

include uefi/Makefile

