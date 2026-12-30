#include "editor_ownable_adv_object.h"

t_editor_ownable_adv_object::~t_editor_ownable_adv_object()
{
}

void t_editor_ownable_adv_object::set_owner(t_player_color owner)
{
	m_owner = owner;
}

bool t_editor_abstract_playable_adv_object::is_playable() const
{
	return true;
}

t_editor_playable_adv_object::~t_editor_playable_adv_object()
{
}

t_player_color t_editor_playable_adv_object::get_owner() const
{
	return t_editor_ownable_adv_object::get_owner();
}

void t_editor_playable_adv_object::set_owner(t_player_color owner)
{
	t_editor_ownable_adv_object::set_owner(owner);
}
