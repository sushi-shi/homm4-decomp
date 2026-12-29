#include "precompiled.h"

#include "editor_ownable_stationary_adv_object.h"

t_editor_adv_object& t_editor_ownable_stationary_adv_object::get_object()
{
	return *this;
}

t_editor_adv_object const& t_editor_ownable_stationary_adv_object::get_object() const
{
	return *this;
}

t_player_color t_editor_ownable_stationary_adv_object::get_player_color() const
{
	return get_owner();
}

void t_editor_ownable_stationary_adv_object::set_owner(t_player_color owner)
{
	set_flag_color(owner);
	t_editor_ownable_adv_object::set_owner(owner);
}
