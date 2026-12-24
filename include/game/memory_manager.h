// How much memory there is.
#ifndef MEMORY_MANAGER_H
#define MEMORY_MANAGER_H

void          discard_free_memory();
unsigned long get_allocated_memory();
unsigned long get_total_physical_memory();
void          set_fast_memory_debug(); // does nothing in this build

#endif
