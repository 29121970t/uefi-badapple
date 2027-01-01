#include "buffers.h"
#include <uefi.h>

int initBuffer(buffer_t * buffer_ptr, size_t size){
  buffer_ptr->size = size;
  buffer_ptr->data = malloc(size);
  if(!buffer_ptr->data)
    return -1;
  return 0;
}

void convertToBuffer(buffer_t * buffer_ptr, size_t size, void * data_ptr){
  buffer_ptr->size = size;
  buffer_ptr->data = data_ptr;
}

void freeBuffer(buffer_t * buffer_ptr){
  free(buffer_ptr->data);
  buffer_ptr->data = NULL;
}
