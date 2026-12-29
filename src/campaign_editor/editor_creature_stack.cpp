#include "stdafx.h"

#include "editor_creature_stack.h"

#include "editor_army_stack_visitor.h"
#include "streambuf_operators.h"

static int const k_file_version = 1; // 0 had no artifacts

void t_editor_creature_stack::accept(t_editor_army_stack_visitor& visitor)
{
	visitor.visit(*this);
}

void t_editor_creature_stack::accept(t_editor_army_stack_visitor& visitor) const
{
	visitor.visit(*this);
}

VA(0x00576490, 0x7d)
std::auto_ptr<t_editor_army_stack> t_editor_creature_stack::clone() const
{
	return std::auto_ptr<t_editor_army_stack>(new t_editor_creature_stack(*this));
}

void t_editor_creature_stack::export_text(std::ostream& stream) const
{
}

VA(0x00576510, 0x3)
bool t_editor_creature_stack::has_text() const
{
	return false;
}

void t_editor_creature_stack::import_text(std::istream& stream)
{
}

VA(0x00576520, 0x146)
bool t_editor_creature_stack::read(std::streambuf& stream)
{
	int creature_type;
	int count;

	try
	{
		int version = get<unsigned short>(stream);

		if (version < 0 || version > k_file_version)
			return false;
		creature_type = get<short>(stream);
		if (creature_type != k_creature_none && (creature_type < 0 || creature_type >= k_creature_count))
			return false;
		count = get<short>(stream);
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

VA(0x00576670, 0x10c)
bool t_editor_creature_stack::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_file_version);
		put<short>(stream, m_creature_type);
		put<short>(stream, m_count);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return t_editor_army_stack::write(stream);
}
