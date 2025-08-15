#ifndef THREAD_H
#define THREAD_H

#include "import.h"
#include "image.h"

// void mainloop();
void *mainloop(void *threadp);
void Inital_frame_discard();


#endif // THREAD_H