#include "precompiled.h"

#include "editor_adv_object.h"

#include "editor_adv_object_visitor.h"
#include "streambuf_operators.h"

namespace
{
	i32 const k_version = 0;
}

void t_editor_adv_object::accept(t_editor_adv_object_visitor& visitor)
{
	visitor.visit(*this);
}

void t_editor_adv_object::accept(t_editor_adv_object_visitor& visitor) const
{
	visitor.visit(*this);
}

// An object has no text of its own.
void t_editor_adv_object::export_text(std::ostream& stream) const
{
}

bool t_editor_adv_object::has_text() const
{
	return false;
}

void t_editor_adv_object::import_text(std::istream& stream)
{
}

// Only the version stands in the file.
bool t_editor_adv_object::read(std::streambuf& stream)
{
	try
	{
		i32 version = get<u16>(stream);

		if (version < 0 || version > k_version)
			return false;
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

bool t_editor_adv_object::write(std::streambuf& stream) const
{
	try
	{
		put<u16>(stream, k_version);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
