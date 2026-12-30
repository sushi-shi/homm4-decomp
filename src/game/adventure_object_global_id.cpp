#include "precompiled.h"

#include "adventure_object_global_id.h"

#include "screen_point.h"
#include "streambuf_operators.h"

unsigned int read_adventure_global_id(std::streambuf& stream)
{
	unsigned int global_id = get<int>(stream);
	return global_id;
}

void write_adventure_global_id(std::streambuf& stream, unsigned int id)
{
	put<int>(stream, id);
}

t_adventure_global_id_factory::t_adventure_global_id_factory()
	: m_counter(k_first_global_id)
{
}

unsigned int t_adventure_global_id_factory::get_new_id()
{
	return m_counter++;
}

// Never called.
unsigned int t_adventure_global_id_factory::get_id_counter()
{
	return m_counter;
}

void t_adventure_global_id_factory::set_id_counter(unsigned int const& counter)
{
	m_counter = counter;
}

void t_adventure_global_id_factory::read(std::streambuf& stream)
{
	m_counter = get<int>(stream);
}

void t_adventure_global_id_factory::write(std::streambuf& stream)
{
	put<int>(stream, m_counter);
}
