#include "precompiled.h"

#include "adventure_object_global_id.h"

// Evidence: the game has a copy of k_pi here. Another header may have brought it.
#include "screen_point.h"
#include "streambuf_operators.h"
#include "va.h"

VA(0x004fb5a0, 0x38)
unsigned int read_adventure_global_id(std::streambuf& stream)
{
	unsigned int global_id = get<int>(stream);
	return global_id;
}

VA(0x004fb5e0, 0x3c)
void write_adventure_global_id(std::streambuf& stream, unsigned int id)
{
	put<int>(stream, id);
}

VA(0x004fb620, 0x9)
t_adventure_global_id_factory::t_adventure_global_id_factory()
	: m_counter(1)
{
}

VA(0x004fb630, 0x8)
unsigned int t_adventure_global_id_factory::get_new_id()
{
	return m_counter++;
}

// Dead in retail (never called).
unsigned int t_adventure_global_id_factory::get_id_counter()
{
	return m_counter;
}

VA(0x004fb640, 0xb)
void t_adventure_global_id_factory::set_id_counter(unsigned int const& counter)
{
	m_counter = counter;
}

VA(0x004fb650, 0x40)
void t_adventure_global_id_factory::read(std::streambuf& stream)
{
	m_counter = get<int>(stream);
}

VA(0x004fb690, 0x3c)
void t_adventure_global_id_factory::write(std::streambuf& stream)
{
	put<int>(stream, m_counter);
}
