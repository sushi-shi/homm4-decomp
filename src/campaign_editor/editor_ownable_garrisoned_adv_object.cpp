#include "fixed_ints.h"
#include "editor_ownable_garrisoned_adv_object.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "map_version.h"
#include "streambuf_operators.h"

namespace
{
	i32 const k_version = k_garrison_map_version_with_garrison;

	t_editor_adv_object_type_registration<t_editor_ownable_garrisoned_adv_object> const k_registration(k_adv_object_mine);
	t_editor_adv_object_type_registration<t_editor_ownable_garrisoned_adv_object> const k_garrison_registration(k_adv_object_garrison);
}

void t_editor_ownable_garrisoned_adv_object::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_garrisoned_adv_object::accept(visitor);
}

void t_editor_ownable_garrisoned_adv_object::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_garrisoned_adv_object::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_ownable_garrisoned_adv_object::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_ownable_garrisoned_adv_object(*this));
}

void t_editor_ownable_garrisoned_adv_object::get_alignments(t_alignment_set& result) const
{
	get_garrison().get_alignments(result);
}

t_editor_adv_object& t_editor_ownable_garrisoned_adv_object::get_object()
{
	return *this;
}

t_editor_adv_object const& t_editor_ownable_garrisoned_adv_object::get_object() const
{
	return *this;
}

t_player_color t_editor_ownable_garrisoned_adv_object::get_player_color() const
{
	return get_owner();
}

bool t_editor_ownable_garrisoned_adv_object::is_playable() const
{
	return has_garrison() && !get_garrison().is_empty() && m_can_remove_garrison;
}

// Before version 1 the object had no owner, and before version 2 the garrison could always leave.
bool t_editor_ownable_garrisoned_adv_object::read(std::streambuf& stream)
{
	u16 version = get<u16>(stream);

	if (version > k_version)
		return false;

	t_player_color owner;

	if (version >= k_garrison_map_version_with_owner)
	{
		owner = t_player_color(get<u8>(stream));
		if (owner < 0 || owner >= k_player_color_count)
			return false;
	}
	else
		owner = k_player_gray;
	set_owner(owner);

	u16 garrison_version;

	if (version >= k_garrison_map_version_with_garrison)
	{
		if (owner != k_player_gray)
			m_can_remove_garrison = get<u8>(stream) != 0;
		garrison_version = 1;
	}
	else
		garrison_version = 0;
	return t_editor_garrisoned_adv_object::read(stream, garrison_version);
}

void t_editor_ownable_garrisoned_adv_object::set_owner(t_player_color owner)
{
	set_flag_color(owner);
	t_editor_playable_adv_object::set_owner(owner);
}

bool t_editor_ownable_garrisoned_adv_object::write(std::streambuf& stream) const
{
	put<u16>(stream, k_version);
	put<u8>(stream, get_owner());
	if (get_owner() != k_player_gray)
		put<u8>(stream, m_can_remove_garrison);
	return write_data(stream);
}
