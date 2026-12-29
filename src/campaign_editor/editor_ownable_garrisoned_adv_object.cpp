#include "stdafx.h"

#include "editor_ownable_garrisoned_adv_object.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "map_version.h"
#include "streambuf_operators.h"

namespace
{
	int const k_version = k_garrison_map_version_with_garrison;

	t_editor_adv_object_type_registration<t_editor_ownable_garrisoned_adv_object> const k_mine_registration(k_adv_object_mine);
	t_editor_adv_object_type_registration<t_editor_ownable_garrisoned_adv_object> const k_garrison_registration(k_adv_object_garrison);
}

VA(0x00580b40, 0x24)
void t_editor_ownable_garrisoned_adv_object::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_garrisoned_adv_object::accept(visitor);
}

VA(0x00580b70, 0x24)
void t_editor_ownable_garrisoned_adv_object::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_garrisoned_adv_object::accept(visitor);
}

VA(0x00580ba0, 0x10b)
std::auto_ptr<t_abstract_adv_object> t_editor_ownable_garrisoned_adv_object::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_ownable_garrisoned_adv_object(*this));
}

VA(0x00580f90, 0x13)
void t_editor_ownable_garrisoned_adv_object::get_alignments(t_alignment_set& result) const
{
	get_garrison().get_alignments(result);
}

VA(0x00580fb0, 0x4)
t_editor_adv_object& t_editor_ownable_garrisoned_adv_object::get_object()
{
	return *this;
}

// Evidence: folded with the function above.
t_editor_adv_object const& t_editor_ownable_garrisoned_adv_object::get_object() const
{
	return *this;
}

VA(0x00580fc0, 0x9)
t_player_color t_editor_ownable_garrisoned_adv_object::get_player_color() const
{
	return get_owner();
}

VA(0x00580fd0, 0x2b)
bool t_editor_ownable_garrisoned_adv_object::is_playable() const
{
	return has_garrison() && !get_garrison().is_empty() && m_can_remove_garrison;
}

// Before version 1 the object had no owner, and before version 2 the garrison could always leave.
VA(0x00581000, 0x11b)
bool t_editor_ownable_garrisoned_adv_object::read(std::streambuf& stream)
{
	unsigned short version = get<unsigned short>(stream);

	if (version > k_version)
		return false;

	t_player_color owner;

	if (version >= k_garrison_map_version_with_owner)
	{
		owner = t_player_color(get<unsigned char>(stream));
		if (owner < 0 || owner >= k_player_color_count)
			return false;
	}
	else
		owner = k_player_gray;
	set_owner(owner);

	unsigned short garrison_version;

	if (version >= k_garrison_map_version_with_garrison)
	{
		if (owner != k_player_gray)
			m_can_remove_garrison = get<unsigned char>(stream) != 0;
		garrison_version = 1;
	}
	else
		garrison_version = 0;
	return t_editor_garrisoned_adv_object::read(stream, garrison_version);
}

VA(0x00581120, 0x1e)
void t_editor_ownable_garrisoned_adv_object::set_owner(t_player_color owner)
{
	set_flag_color(owner);
	t_editor_playable_adv_object::set_owner(owner);
}

VA(0x00581140, 0xc8)
bool t_editor_ownable_garrisoned_adv_object::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, k_version);
	put<unsigned char>(stream, get_owner());
	if (get_owner() != k_player_gray)
		put<unsigned char>(stream, m_can_remove_garrison);
	return write_data(stream);
}
