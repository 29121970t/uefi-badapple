# define which architecture you're targeting
ARCH = x86_64
# define your target file here
TARGET = SasOsLoader.efi
#define your sources here
SRCS = $(wildcard src/*.c)
# define your default compiler flags
CFLAGS = -pedantic -Wall -Wextra -Werror -std=c23 -O3 -I./lib
# define your default linker flags
#LDFLAGS =
# define your additional libraries here


# leave the hard work and all the rest to posix-uefi
# set this if you want GNU gcc + ld + objcopy instead of LLVM Clang + Lld
#USE_GCC = 1

all: libz.a

test: all
	$(shell ./scripts/qemu_test.sh)
	
libz.a:
	$(MAKE) -C lib/zlib libz.a

clean:
	$(MAKE) -C lib/posix-uefi/uefi clean
	$(MAKE) -C lib/zlib clean
	rm src/*.o
	rm *.efi
	rm *.bin

include uefi/Makefile

