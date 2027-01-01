VIDEO = Bad\ Apple!!.mp4

PLAYER = player.efi
PLAYER_SRC = src/player/

COMPRESSOR = src/compressor/compressor
COMPRESSOR_SRC = src/compressor

ARCHIVE = archive.bin

all: $(PLAYER) $(ARCHIVE)


frames: $(VIDEO)
	-rm -rf frames
	mkdir -p frames
	python scripts/extract_frames.py $(VIDEO) frames

archive.bin: frames $(COMPRESSOR)
	./$(COMPRESSOR) frames $(ARCHIVE)

$(PLAYER): $(PLAYER_SRC)/*.c
	$(MAKE) -C $(PLAYER_SRC)
	cp $(PLAYER_SRC)/$(PLAYER) $(PLAYER) 

$(COMPRESSOR): $(COMPRESSOR_SRC)/*.c
	$(MAKE) -C $(COMPRESSOR_SRC)

clean:
	$(MAKE) -C &(COMPRESSOR_SRC) clean
	$(MAKE) -C src/player clean
	$(MAKE) -C lib/zlib clean
	$(MAKE) -C lib/posix-uefi/uefi clean

	-rm -rf frames
	-rm $(ARCHIVE)

test: all
	$(shell ./scripts/qemu_test.sh)