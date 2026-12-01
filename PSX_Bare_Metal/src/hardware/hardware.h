#ifndef HARDWARE_H
#define HARDWARE_H

#include <region.h>
#include <dma.h>
#include <cdrom.h>
#include <spu.h>
#include <gpu.h>
#include <gte.h>
#include <sio.h>
#include <interrupts.h>


#define CPU_FREQ 0x204CC00

extern void delay_microseconds(size_t microseconds);

char *ram_debug(const char *msg, bool isr);

#endif