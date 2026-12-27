/*
 * The marks of the linker that SmartHeap's `malloc` stands in the program: the functions of the C library by the names that their
 * import from a DLL would have.
 */
#include <malloc.h>

#include "shi.h"

int SmartHeap_malloc = 1;

void* _imp__malloc = malloc;

void* _imp__calloc = calloc;

void* _imp__realloc = realloc;

void* _imp__free = free;

void* _imp___expand = _expand;

void* _imp___msize = _msize;

void* _imp___heapadd = _heapadd;

void* _imp___heapchk = _heapchk;

void* _imp___heapset = _heapset;

void* _imp___heapwalk = _heapwalk;

void* _imp___heapused = _heapused;

void* _imp___heapmin = _heapmin;
