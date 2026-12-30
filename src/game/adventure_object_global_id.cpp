#include "precompiled.h"

#include "adventure_object_global_id.h"

#include "screen_point.h"
#include "streambuf_operators.h"

u32 read_adventure_global_id(std::streambuf& stream)
{
	u32 global_id = get<i32>(stream);
	return global_id;
}

void write_adventure_global_id(std::streambuf& stream, u32 id)
{
	put<i32>(stream, id);
}

t_adventure_global_id_factory::t_adventure_global_id_factory()
	: m_counter(k_first_global_id)
{
}

u32 t_adventure_global_id_factory::get_new_id()
{
	return m_counter++;
}

// Never called.
u32 t_adventure_global_id_factory::get_id_counter()
{
	return m_counter;
}

void t_adventure_global_id_factory::set_id_counter(u32 const& counter)
{
	m_counter = counter;
}

void t_adventure_global_id_factory::read(std::streambuf& stream)
{
	m_counter = get<i32>(stream);
}

void t_adventure_global_id_factory::write(std::streambuf& stream)
{
	put<i32>(stream, m_counter);
}
