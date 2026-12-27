// How much memory there is.
#ifndef MEMORY_MANAGER_H
#define MEMORY_MANAGER_H

void          discard_free_memory();
u32           get_allocated_memory();
u32           get_total_physical_memory();
void          set_fast_memory_debug(); // does nothing

#endif
