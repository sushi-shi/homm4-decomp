#include "stdafx.h"

#include "editor_outpost.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "streambuf_operators.h"

namespace
{
	int const k_version = 1;

	t_editor_adv_object_type_registration<t_editor_outpost> const k_registration(k_adv_object_outpost);
}

VA(0x0057fda0, 0x24)
void t_editor_outpost::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_ownable_stationary_adv_object::accept(visitor);
}

VA(0x0057fdd0, 0x24)
void t_editor_outpost::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_ownable_stationary_adv_object::accept(visitor);
}

VA(0x0057fe00, 0x10a)
std::auto_ptr<t_abstract_adv_object> t_editor_outpost::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_outpost(*this));
}

// The owner came with version 1.
VA(0x0057ffb0, 0xf1)
bool t_editor_outpost::read(std::streambuf& stream)
{
	t_player_color owner;

	try
	{
		int version = get<unsigned short>(stream);

		if (version < 0 || version > k_version)
			return false;
		if (version >= 1)
		{
			owner = t_player_color(get<unsigned char>(stream));
			if (owner < 0 || owner >= k_player_color_count)
				return false;
		}
		else
			owner = k_player_gray;
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	set_owner(owner);
	return true;
}

VA(0x005800b0, 0xc8)
bool t_editor_outpost::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
		put<unsigned char>(stream, t_editor_ownable_stationary_adv_object::get_owner());
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
