#ifndef LIB_BUFFERS_GUARD
#define LIB_BUFFERS_GUARD
struct buffer_s {
  size_t size;
  size_t used;
  void * data;
};

typedef struct buffer_s buffer_t;

int initBuffer(buffer_t * buffer_ptr, size_t size);

void convertToBuffer(buffer_t * buffer_ptr, size_t size, void * data_ptr);
#endif