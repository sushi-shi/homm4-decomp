/*
 * The same pointer as in smart_heap_first.c, once more. In the order of the project it stands between skill_set.cpp and
 * sorted_clip_list.cpp.
 *
 * Evidence: the same pointer stands between the data of these two, only in Complete, and only Complete's Rich header counts one
 * more C object than that of 2.2. The names are ours.
 */
extern int SmartHeap_malloc;

static int* g_smart_heap = &SmartHeap_malloc;
