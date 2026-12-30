// Names SmartHeap's variables, so that the linker takes `malloc` and `new` from its libraries
// and not from the runtime.
#include "stdafx.h"

extern "C" i32 SmartHeap_malloc;
extern "C" i32 SmartHeap_new;

static i32* g_smart_heap_malloc = &SmartHeap_malloc;
static i32* g_smart_heap_new = &SmartHeap_new;
