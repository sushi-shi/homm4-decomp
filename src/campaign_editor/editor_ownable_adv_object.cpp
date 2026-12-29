#include "stdafx.h"

#include "editor_ownable_adv_object.h"

VA(0x00580470, 0x7)
t_editor_ownable_adv_object::~t_editor_ownable_adv_object()
{
}

// Evidence: this function and the next set_owner are folded with an equal one at 0x00545f30.
void t_editor_ownable_adv_object::set_owner(t_player_color owner)
{
	m_owner = owner;
}

bool t_editor_abstract_playable_adv_object::is_playable() const
{
	return true;
}

VA(0x00580480, 0x24)
t_editor_playable_adv_object::~t_editor_playable_adv_object()
{
}

VA(0x005804b0, 0x4)
t_player_color t_editor_playable_adv_object::get_owner() const
{
	return t_editor_ownable_adv_object::get_owner();
}

void t_editor_playable_adv_object::set_owner(t_player_color owner)
{
	t_editor_ownable_adv_object::set_owner(owner);
}
