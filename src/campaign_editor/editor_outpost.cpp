#include "fixed_ints.h"
#include "editor_outpost.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "streambuf_operators.h"

namespace
{
	i32 const k_version = 1;

	t_editor_adv_object_type_registration<t_editor_outpost> const k_registration(k_adv_object_outpost);
}

void t_editor_outpost::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_ownable_stationary_adv_object::accept(visitor);
}

void t_editor_outpost::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_ownable_stationary_adv_object::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_outpost::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_outpost(*this));
}

// The owner came with version 1.
bool t_editor_outpost::read(std::streambuf& stream)
{
	t_player_color owner;

	try
	{
		i32 version = get<u16>(stream);

		if (version < 0 || version > k_version)
			return false;
		if (version >= 1)
		{
			owner = t_player_color(get<u8>(stream));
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

bool t_editor_outpost::write(std::streambuf& stream) const
{
	try
	{
		put<u16>(stream, k_version);
		put<u8>(stream, t_editor_ownable_stationary_adv_object::get_owner());
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
