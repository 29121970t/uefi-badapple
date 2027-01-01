#include <fcntl.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <turbojpeg.h>
#include <unistd.h>
#include <zlib.h>
#include <dirent.h>
#include <string.h>

#define IMAGE_SIZE (480 * 360 * 4)

int compressFrame(const char *file, tjhandle turboJpeg, void **buffer,
                  size_t *bufferSize) {
  if (!file || !turboJpeg || !buffer || !bufferSize)
    return -1;
  static void *compressedBuffer = NULL;
  static z_streamp stream = NULL;
  int status = 0;

  if (compressedBuffer) {
    free(compressedBuffer);
  }

  if (!stream) {
    stream = calloc(1, sizeof(z_stream));
    stream->zalloc = Z_NULL;
    stream->zfree = Z_NULL;
    if(!stream){
      perror("malloc()");
      return 1;
    }
    status = deflateInit(stream, 4);
    if(status) {
      perror("deflateInit()");
      return 1;
    }
  }

  int jpegFile = open(file, O_RDONLY);
  if (jpegFile < 0) {
    perror("open");
    return 1;
  }

  struct stat jpegFileStat;
  if (fstat(jpegFile, &jpegFileStat)) {
    return 1;
  }

  void *jpegBuffer = malloc(jpegFileStat.st_size);
  if (read(jpegFile, jpegBuffer, jpegFileStat.st_size) < 0) {
    return 1;
  }

  void *rawImageBuffer = tj3Alloc(IMAGE_SIZE);

  status = tj3Decompress8(turboJpeg, jpegBuffer, jpegFileStat.st_size,
                              rawImageBuffer, 0, TJPF_BGRX);
  if (status < 0) {
    perror("tj3Decompress8()");
    return 1;
  }

  size_t compressedBufferLen = deflateBound(stream, IMAGE_SIZE);
  compressedBuffer = malloc(compressedBufferLen);
  if(!compressedBuffer){
    perror("malloc()");
    return 1;
  }

  stream->avail_in = IMAGE_SIZE;
  stream->next_in = rawImageBuffer;
  stream->avail_out = compressedBufferLen;
  stream->next_out = compressedBuffer;

  status = deflate(stream, Z_FULL_FLUSH);
  if (status != Z_OK) {
    return 1;
  }

  *buffer = compressedBuffer;
  *bufferSize = compressedBufferLen - stream->avail_out;
  tj3Free(jpegBuffer);
  close(jpegFile);
  return 0;
}

int isFile(const struct dirent * ent){
  return ent->d_type == DT_REG;
}
int cmpFilenames(const struct dirent ** a, const struct dirent ** b){
  int numA = atoi((*a)->d_name);
  int numB = atoi((*b)->d_name);
  return numA - numB;
}

int main(int argc, char *argv[]) {
  (void)argc;
  tjhandle turboJpeg = tj3Init(TJINIT_DECOMPRESS);
  void *compressedBuffer = NULL;
  size_t compressedBufferLen = 0;


  int outFd = open(argv[2], O_CREAT | O_WRONLY, S_IREAD | S_IWUSR);

  
  struct dirent ** srcFiles = NULL;
  scandir(argv[1], &srcFiles, isFile, cmpFilenames);
  chdir(argv[1]);

  for (int i = 0; srcFiles[i]; i++) {
    
    int status = compressFrame(srcFiles[i]->d_name, turboJpeg, &compressedBuffer,
                               &compressedBufferLen);
    if (status) {
      perror("compressFrame");
    }
    write(outFd, compressedBuffer, compressedBufferLen);
  }


  return 0;
}
