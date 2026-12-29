// Names SmartHeap's variables, so that the linker takes `malloc` and `new` from its libraries
// and not from the runtime.
//
// Evidence: pointers to the two variables, 0x00816d78 and 0x00816d74, stand together twice in .data
// and nothing reads them: at 0x007dd230, in front of the data of all other objects, and at
// 0x00814898, between those of standard_c_file and streambuf_operators. So this text is in the
// program twice, as the C file with the one pointer is in the game (src/game/smart_heap_first.c).
// The object at 0x00401000 is the first of the two. The game's debug build calls the first variable
// SmartHeap_malloc. The name of the second and those of the pointers are ours.
#include "stdafx.h"

extern "C" int SmartHeap_malloc;
extern "C" int SmartHeap_new;

static int* g_smart_heap_malloc = &SmartHeap_malloc;
static int* g_smart_heap_new = &SmartHeap_new;
