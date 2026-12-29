#include "stdafx.h"

#include "editor_windmill.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "streambuf_operators.h"

namespace
{
	int const k_version = 2;

	t_editor_adv_object_type_registration<t_editor_windmill> const k_registration(k_adv_object_windmill);
}

VA(0x005bd100, 0x21)
void t_editor_windmill::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_ownable_scriptable_stationary_adv_object::accept(visitor);
}

VA(0x005bd130, 0x21)
void t_editor_windmill::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_ownable_scriptable_stationary_adv_object::accept(visitor);
}

VA(0x005bd160, 0x16b)
std::auto_ptr<t_abstract_adv_object> t_editor_windmill::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_windmill(*this));
}

// The owner came with version 1, the events with version 2.
//
// Retail bug: nobody catches t_state::t_read_failure here, as the lighthouse does. A map that ends
// in the events of a windmill is not refused; the exception goes on to whoever loads the map.
//
// Chosen for the match, not proven: state_version as a separate local.
VA(0x005bd3c0, 0x150)
bool t_editor_windmill::read(std::streambuf& stream)
{
	try
	{
		int version = get<unsigned short>(stream);

		if (version < 0 || version > k_version)
			return false;

		t_player_color owner;

		if (version >= 1)
		{
			owner = t_player_color(get<unsigned char>(stream));
			if (owner < 0 || owner >= k_player_color_count)
				return false;
		}
		else
			owner = k_player_gray;

		int const state_version = version >= 2 ? 1 : 0;
		t_state   state(stream, state_version);

		set_owner(owner);
		swap(state);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x005bd510, 0xd3)
bool t_editor_windmill::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
		put<unsigned char>(stream, get_owner());
		if (!write_state(stream))
			return false;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
