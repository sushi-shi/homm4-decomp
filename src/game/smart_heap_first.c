/*
 * Names SmartHeap's variable, so that the linker takes `malloc` and `new` from haw32m.lib and not from the runtime. This file
 * comes in front of all others.
 *
 * Evidence: a pointer to the variable, 0x00a88f44, stands in front of the data of the first C++ file, and nothing reads it. Every
 * version of the game has it, and in every one the Rich header counts a C object that was loaded before all C++ objects. The
 * debug build of October 2002 calls the variable SmartHeap_malloc. The names of the file and of the pointer are ours.
 */
extern int SmartHeap_malloc;

static int* g_smart_heap = &SmartHeap_malloc;
