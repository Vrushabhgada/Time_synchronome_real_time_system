#ifndef UTILITIES_H
#define UTILITIES_H

#include "import.h"



void open_device(char* dev_name);
void init_device(char *dev_name);
void start_capturing(void);
void stop_capturing(void);
void uninit_device(void);
void close_device(void);
int setup_timer(void);
void set_scheduler(pthread_attr_t *fifo_sched_attr, struct sched_param *fifo_param, int Priority,int cpu);



#endif // UTILITIES_H
