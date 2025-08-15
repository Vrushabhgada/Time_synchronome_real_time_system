#include "import.h"

#define FRAME_WIDTH 1280
#define FRAME_HEIGHT 960
#define FRAME_BUFFER_SIZE (FRAME_WIDTH * FRAME_HEIGHT)
#define FRAME_QUEUE_LENGTH 20

typedef struct
{
    unsigned char buffers[FRAME_QUEUE_LENGTH][FRAME_BUFFER_SIZE];
    int head;  // Index to write
    int tail;  // Index to read
    int count; // How many frames are in the queue
    int size[FRAME_QUEUE_LENGTH];
    char ppm_dumpname[FRAME_QUEUE_LENGTH][60];
    char ppm_header[FRAME_QUEUE_LENGTH][60];
    Image_Type type[FRAME_QUEUE_LENGTH];
    struct timespec timestamp[FRAME_QUEUE_LENGTH]; 
    pthread_mutex_t lock;
} FrameFIFO;

extern FrameFIFO read_to_process, process_to_save;

void frame_fifo_init(FrameFIFO *q);
int frame_fifo_push(FrameFIFO *q, const unsigned char *buffer, int size,Image_Type type, const struct timespec *ts);
int frame_fifo_pop(FrameFIFO *q, unsigned char *out_buffer, int *out_size,Image_Type *out_type, struct timespec *out_ts);
