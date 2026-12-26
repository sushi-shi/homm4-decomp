/*
 * The marks of the linker that SmartHeap's `malloc` stands in the program: the functions of the C library by the names that their
 * import from a DLL would have.
 */
#include <malloc.h>

#include "shi.h"

DATA_AT(0x00a88f44)
int SmartHeap_malloc = 1;

DATA_AT(0x00a88f48)
void* _imp__malloc = malloc;

DATA_AT(0x00a88f4c)
void* _imp__calloc = calloc;

DATA_AT(0x00a88f50)
void* _imp__realloc = realloc;

DATA_AT(0x00a88f54)
void* _imp__free = free;

DATA_AT(0x00a88f58)
void* _imp___expand = _expand;

DATA_AT(0x00a88f5c)
void* _imp___msize = _msize;

DATA_AT(0x00a88f60)
void* _imp___heapadd = _heapadd;

DATA_AT(0x00a88f64)
void* _imp___heapchk = _heapchk;

DATA_AT(0x00a88f68)
void* _imp___heapset = _heapset;

DATA_AT(0x00a88f6c)
void* _imp___heapwalk = _heapwalk;

DATA_AT(0x00a88f70)
void* _imp___heapused = _heapused;

DATA_AT(0x00a88f74)
void* _imp___heapmin = _heapmin;
