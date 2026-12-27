#include "stdafx.h"

#include "editor_adv_object.h"

#include "editor_adv_object_visitor.h"
#include "streambuf_operators.h"

namespace
{
	int const k_version = 0;
}

VA(0x0053e950, 0x12)
void t_editor_adv_object::accept(t_editor_adv_object_visitor& visitor)
{
	visitor.visit(*this);
}

VA(0x0053e970, 0x12)
void t_editor_adv_object::accept(t_editor_adv_object_visitor& visitor) const
{
	visitor.visit(*this);
}

// An object has no text of its own.
//
// Evidence: the classes that have texts call these three, so they are no inline functions. LINK
// folded them with equal functions of other objects (0x004326e0, 0x00576510), so where they
// stand among the functions of this file is not known.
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
VA(0x0053e990, 0x96)
bool t_editor_adv_object::read(std::streambuf& stream)
{
	try
	{
		int version = get<unsigned short>(stream);

		if (version < 0 || version > k_version)
			return false;
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x0053ea30, 0x89)
bool t_editor_adv_object::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
