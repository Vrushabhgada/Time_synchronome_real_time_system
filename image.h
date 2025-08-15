#ifndef IMAGE_H
#define IMAGE_H

#include "import.h"

int read_frame(int useFrame);
void *process_image(void *threadp);
void *write_Back(void *threadp);

#endif // IMAGE_H
