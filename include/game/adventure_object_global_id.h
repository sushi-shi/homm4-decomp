// The numbers that a map gives its objects, in a saved game.
#ifndef ADVENTURE_OBJECT_GLOBAL_ID_H
#define ADVENTURE_OBJECT_GLOBAL_ID_H

#include <streambuf>

#include "fixed_ints.h"

// The map numbers its objects from the second of these on; the first stands for no object.
u32 const k_no_global_id = 0;
u32 const k_first_global_id = 1;

class t_adventure_global_id_factory
{
public:
	t_adventure_global_id_factory();

	u32 get_id_counter();
	u32 get_new_id();
	void         read(std::streambuf& stream);
	void         set_id_counter(u32 const& counter);
	void         write(std::streambuf& stream);

private:
	u32 m_counter;
};

u32 read_adventure_global_id(std::streambuf& stream);
void         write_adventure_global_id(std::streambuf& stream, u32 id);

#endif
