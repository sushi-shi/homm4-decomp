// The numbers that a map gives its objects, in a saved game.
#ifndef ADVENTURE_OBJECT_GLOBAL_ID_H
#define ADVENTURE_OBJECT_GLOBAL_ID_H

#include <streambuf>

// The map numbers its objects from the second of these on; the first stands for no object.
//
// Evidence: the names are ours.
unsigned int const k_no_global_id = 0;
unsigned int const k_first_global_id = 1;

class t_adventure_global_id_factory
{
public:
	t_adventure_global_id_factory();

	unsigned int get_id_counter();
	unsigned int get_new_id();
	void         read(std::streambuf& stream);
	void         set_id_counter(unsigned int const& counter);
	void         write(std::streambuf& stream);

private:
	unsigned int m_counter;
}; // SIZE(t_adventure_global_id_factory, 0x4)

unsigned int read_adventure_global_id(std::streambuf& stream);
void         write_adventure_global_id(std::streambuf& stream, unsigned int id);

#endif
