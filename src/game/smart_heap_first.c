/*
 * Names SmartHeap's variable, so that the linker takes `malloc` and `new` from haw32m.lib and not from the runtime. This file
 * comes in front of all others.
 */
extern int SmartHeap_malloc;

static int* g_smart_heap = &SmartHeap_malloc;
