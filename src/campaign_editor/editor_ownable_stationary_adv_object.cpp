#include "stdafx.h"

#include "editor_ownable_stationary_adv_object.h"

// Evidence: both functions are folded with an equal one at 0x005b8b50.
t_editor_adv_object& t_editor_ownable_stationary_adv_object::get_object()
{
	return *this;
}

t_editor_adv_object const& t_editor_ownable_stationary_adv_object::get_object() const
{
	return *this;
}

VA(0x00582110, 0x4)
t_player_color t_editor_ownable_stationary_adv_object::get_player_color() const
{
	return get_owner();
}

VA(0x00582120, 0x1e)
void t_editor_ownable_stationary_adv_object::set_owner(t_player_color owner)
{
	set_flag_color(owner);
	t_editor_ownable_adv_object::set_owner(owner);
}
