#include "queue.h"

// Define the global FIFO queues
FrameFIFO read_to_process;
FrameFIFO process_to_save;

void frame_fifo_init(FrameFIFO *q)
{
    q->head = 0;
    q->tail = 0;
    q->count = 0;
    pthread_mutex_init(&q->lock, NULL);
}

int frame_fifo_push(FrameFIFO *q, const unsigned char *buffer, int size,
                    Image_Type type, const struct timespec *ts)
{
    pthread_mutex_lock(&q->lock);

    if (q->count == FRAME_QUEUE_LENGTH)
    {
        pthread_mutex_unlock(&q->lock);
        syslog(LOG_INFO,"queueu full");
        return 0; // queue full
    }

    int index = q->head;

    memcpy(q->buffers[index], buffer, size);
    q->size[index] = size;
    q->type[index] = type;
    q->timestamp[index] = *ts; // ADD THIS LINE

    q->head = (q->head + 1) % FRAME_QUEUE_LENGTH;
    q->count++;

    pthread_mutex_unlock(&q->lock);
    return 1;
}
int frame_fifo_pop(FrameFIFO *q, unsigned char *out_buffer, int *out_size, Image_Type *out_type, struct timespec *out_ts)
{
    pthread_mutex_lock(&q->lock);

    if (q->count == 0)
    {
        pthread_mutex_unlock(&q->lock);
        return 0; // queue empty
    }

    int index = q->tail;

    // Copy only the valid size
    *out_size = q->size[index];
    memcpy(out_buffer, q->buffers[index], *out_size);

    *out_type = q->type[index];

    *out_ts = q->timestamp[index];

    // Update queue index
    q->tail = (q->tail + 1) % FRAME_QUEUE_LENGTH;
    q->count--;

    pthread_mutex_unlock(&q->lock);
    return 1;
}
