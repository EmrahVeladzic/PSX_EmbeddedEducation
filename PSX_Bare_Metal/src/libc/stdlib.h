#ifndef _STDLIB_H_
#define _STDLIB_H_

#include <stdint.h>
#include <stddef.h>

#define RAND_MAX 32767

void *malloc(size_t size);

void *realloc(void *ptr, size_t size);

void free(void *ptr);

void srand(uint32_t seed);

int rand();

#endif
