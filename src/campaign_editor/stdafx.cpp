// Names SmartHeap's variables, so that the linker takes `malloc` and `new` from its libraries
// and not from the runtime.
#include "stdafx.h"

extern "C" int SmartHeap_malloc;
extern "C" int SmartHeap_new;

static int* g_smart_heap_malloc = &SmartHeap_malloc;
static int* g_smart_heap_new = &SmartHeap_new;
