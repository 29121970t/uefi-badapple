#define Z_SOLO

#include "buffers.h"
#include <zlib/zlib.h>
#include <uefi.h>

#define FRAME_WIDTH 480
#define FRAME_HEIGHT 360

#define RAW_IMAGE_SIZE (FRAME_WIDTH * FRAME_HEIGHT * 4)
#define COMPRESSED_BUFFER_SIZE 4096

int fileSize(FILE *file) {
  fseek(file, 0, SEEK_END);
  int size = ftell(file);
  fseek(file, 0, SEEK_SET);
  return size;
}

efi_status_t initTimer(efi_event_t *event_ptr, uint64_t interval) {
  efi_status_t status;

  status = BS->CreateEvent(EVT_TIMER, TPL_APPLICATION, NULL, NULL, event_ptr);
  if (EFI_ERROR(status))
    return status;

  status = BS->SetTimer(*event_ptr, TimerPeriodic, interval);
  if (EFI_ERROR(status))
    return status;

  return status;
}

int slectGOPMode(efi_gop_t *gop_ptr) {
  efi_status_t status;
  gop_ptr->SetMode(gop_ptr, 0);
  for (uint32_t i = 0, max_mode = gop_ptr->Mode->MaxMode; i < max_mode; i++) {
    efi_gop_mode_info_t *info_ptr = NULL;
    uintn_t size = 0;
    status = gop_ptr->QueryMode(gop_ptr, i, &size, &info_ptr);
    if (EFI_ERROR(status)) {
      fprintf(stderr, "QUERY ERROR\n");
      break;
    }
    if (info_ptr->HorizontalResolution == FRAME_WIDTH &&
        info_ptr->VerticalResolution == FRAME_HEIGHT) {
      gop_ptr->SetMode(gop_ptr, i);
      return 0;
    }
  }
  return 1;
}

void *zalloc(voidpf opaque, uInt items, uInt size) {
  (void)opaque;
  void *ptr = calloc(items, size);
  if (!ptr)
    return Z_NULL;
  return ptr;
}
void zfree(voidpf opaque, voidpf ptr) {
  (void)opaque;
  free(ptr);
}

void drawFrame(efi_gop_mode_t *mode, buffer_t *frame, uintn_t height,
               uintn_t width) {
  const uintn_t screen_width = mode->Information->HorizontalResolution;
  uint32_t *screen_buffer = (uint32_t *)mode->FrameBufferBase;
  const uint32_t *frame_buffer = (uint32_t *)frame->data;

  uintn_t pointer = 0;

  //   uintn_t pointer =
  //       ((screen_width - width) + screen_width * (screen_height - height)) /
  //       2;

  for (uintn_t i = 0, max = height * width; i < max;
       i += width, pointer += screen_width) {
    memcpy(&screen_buffer[pointer], &frame_buffer[i], width * 4);
  }
}

int readChunk(FILE *file, buffer_t *buffer) {
  if (feof(file)) {
    return 0;
  }
  int stat = fread(buffer->data, 1, buffer->size, file);
  if (stat <= 0) {
    printf("fread()");
    return -1;
  }
  return stat;
}

int main(void) {
  efi_status_t status;
  efi_guid_t gop_guid = EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
  efi_gop_t *gop_ptr = NULL;
  efi_event_t buffer_swap_event;

  buffer_t compressed_buffer;
  buffer_t raw_buffer;

  FILE *compressedFile = NULL;

  z_stream inflate_stream = {.zalloc = zalloc, .zfree = zfree};

  // init start
  status = BS->LocateProtocol(&gop_guid, NULL, (void **)&gop_ptr);
  if (EFI_ERROR(status) || !gop_ptr) {
    fprintf(stderr, "Unable to get GOP protocol\n");
    return status;
  }

  if (slectGOPMode(gop_ptr)) {
    printf("Unable to select suitable GOP mode. Using defaults.\n");
  }

  status = initTimer(&buffer_swap_event, 333'333);
  if (EFI_ERROR(status)) {
    fprintf(stderr, "Unable to init frame swap timer\n");
    return status;
  }

  status = initBuffer(&compressed_buffer, COMPRESSED_BUFFER_SIZE);
  if (status) {
    fprintf(stderr, "Unable to init compressed_buffer\n");
    return 1;
  }

  status = initBuffer(&raw_buffer, RAW_IMAGE_SIZE);
  if (status) {
    fprintf(stderr, "Unable to init raw_buffer\n");
    return 1;
  }

  compressedFile = fopen("archive.bin", "r");
  if (!compressedFile) {
    fprintf(stderr, "fopen()");
    return 1;
  }

  int stat = inflateInit(&inflate_stream);
  if (stat) {
    fprintf(stderr, "Unable to init inflate_stream");
    return 1;
  }
  // init end

  printf("compressed_buffer size: %u\n", compressed_buffer.size);
  printf("raw_buffer size: %u\n", raw_buffer.size);
  printf("START\n");

  inflate_stream.next_out = (void *)raw_buffer.data;
  inflate_stream.avail_out = raw_buffer.size;

  inflate_stream.next_in = (void *)compressed_buffer.data;
  inflate_stream.avail_in = 0;

  while (inflate_stream.avail_in || !feof(compressedFile)) {
    while (inflate_stream.avail_out) {
      if (!inflate_stream.avail_in) {
        int stat = readChunk(compressedFile, &compressed_buffer);
        if(stat <= 0){
          return 1;
        }
        inflate_stream.next_in = (void *)compressed_buffer.data;
        inflate_stream.avail_in = compressed_buffer.size;
      }
      if (inflate(&inflate_stream, Z_SYNC_FLUSH) != Z_OK) {
        fprintf(stderr, "inflate(): %s\n", inflate_stream.msg);
        return 1;
      }
    }
    drawFrame(gop_ptr->Mode, &raw_buffer, FRAME_HEIGHT, FRAME_WIDTH);
    inflate_stream.avail_out = raw_buffer.size;
    inflate_stream.next_out = raw_buffer.data;

    if (BS->WaitForEvent(1, &buffer_swap_event, NULL) != EFI_SUCCESS) {
      fprintf(stderr, "WaitForEvent()");
      return 1;
    }
  }
  return 0;
}
