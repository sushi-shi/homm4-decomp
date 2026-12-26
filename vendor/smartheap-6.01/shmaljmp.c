/*
 * The marks of the linker that SmartHeap's `malloc` stands in the program: the functions of the C library by the names that their
 * import from a DLL would have.
 */
#include "va.h"

#include <malloc.h>

#include "shi.h"

DATA_AT(0x00a88f44)
int SmartHeap_malloc = 1;

DATA_AT(0x00a88f48)
void* _imp__malloc = malloc;
