#include "stdafx.h"

#include "editor_lighthouse.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "streambuf_operators.h"

namespace
{
	int const k_version = 2;

	t_editor_adv_object_type_registration<t_editor_lighthouse> const k_registration(k_adv_object_lighthouse);
}

VA(0x0057cf50, 0x24)
void t_editor_lighthouse::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_ownable_scriptable_stationary_adv_object::accept(visitor);
}

VA(0x0057cf80, 0x24)
void t_editor_lighthouse::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_ownable_scriptable_stationary_adv_object::accept(visitor);
}

VA(0x0057cfb0, 0x16b)
std::auto_ptr<t_abstract_adv_object> t_editor_lighthouse::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_lighthouse(*this));
}

// The owner came with version 1, the events with version 2.
//
// Chosen for the match, not proven: state_version as a separate local.
VA(0x0057d310, 0x156)
bool t_editor_lighthouse::read(std::streambuf& stream)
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
	catch (t_state::t_read_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x0057d470, 0xd3)
bool t_editor_lighthouse::write(std::streambuf& stream) const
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
