#include "precompiled.h"

#include "editor_creature_stack.h"

#include "streambuf_operators.h"

static i32 const k_file_version = 1; // 0 had no artifacts

std::unique_ptr<t_editor_army_stack> t_editor_creature_stack::clone() const
{
	return std::unique_ptr<t_editor_army_stack>(new t_editor_creature_stack(*this));
}

void t_editor_creature_stack::export_text(std::ostream& stream) const
{
}

bool t_editor_creature_stack::has_text() const
{
	return false;
}

void t_editor_creature_stack::import_text(std::istream& stream)
{
}

bool t_editor_creature_stack::read(std::streambuf& stream)
{
	i32 creature_type;
	i32 count;

	try
	{
		i32 version = get<u16>(stream);

		if (version < 0 || version > k_file_version)
			return false;
		creature_type = get<i16>(stream);
		if (creature_type != k_creature_none && (creature_type < 0 || creature_type >= k_creature_count))
			return false;
		count = get<i16>(stream);
		if (count != 0 && (creature_type == k_creature_none || count <= 0))
			return false;
		if (version >= 1 && !t_editor_army_stack::read(stream))
			return false;
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	m_count = count;
	m_creature_type = t_creature_type(creature_type);
	return true;
}

bool t_editor_creature_stack::write(std::streambuf& stream) const
{
	try
	{
		put<u16>(stream, k_file_version);
		put<i16>(stream, m_creature_type);
		put<i16>(stream, m_count);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return t_editor_army_stack::write(stream);
}
