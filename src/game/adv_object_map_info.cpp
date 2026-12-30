#include "precompiled.h"

#include "adv_object_map_info.h"

#include "adventure_map.h"
#include "player.h"
#include "town_image_level.h"

t_adventure_map* t_adv_object_map_info::get_map() const
{
	return NULL;
}

t_adventure_frame* t_adv_object_map_info::get_adventure_frame() const
{
	return NULL;
}

VA(0x0044c930, 0x34)
t_player* t_adv_object_map_info::get_owner() const
{
	t_adventure_map* map = get_map();

	if (map == NULL)
		return NULL;

	int owner_number = get_owner_number();

	if (owner_number < 0)
		return NULL;
	return &map->get_player(owner_number);
}

VA(0x0044c970, 0x4d)
bool t_adv_object_map_info::is_local_human() const
{
	t_player* owner = get_owner();

	if (owner == NULL)
		return false;
	if (owner->is_computer())
		return false;
	return owner->is_local();
}

int t_adv_object_map_info::get_owner_number() const
{
	return k_no_player_number;
}

VA(0x0044c9c0, 0x11)
t_adv_map_point t_adv_object_map_info::get_position() const
{
	return t_adv_map_point();
}

VA(0x0044c9e0, 0x2f)
bool t_adv_object_map_info::get_virtual_position(t_adv_map_point& result) const
{
	result = get_position();
	return true;
}

t_army* t_adv_object_map_info::get_army()
{
	return NULL;
}

t_army const* t_adv_object_map_info::get_army() const
{
	return NULL;
}

t_ownable_garrisonable_adv_object* t_adv_object_map_info::get_ownable_garrison()
{
	return NULL;
}

t_town* t_adv_object_map_info::get_town()
{
	return NULL;
}

t_adventure_object* t_adv_object_map_info::get_adventure_object()
{
	return NULL;
}

t_creature_array* t_adv_object_map_info::get_creature_array()
{
	return NULL;
}

t_adventure_ai const* t_adv_object_map_info::get_ai() const
{
	return NULL;
}

bool t_adv_object_map_info::is_boat() const
{
	return false;
}

bool t_adv_object_map_info::is_actor() const
{
	return false;
}

t_town_image_level t_adv_object_map_info::get_castle_level() const
{
	return k_town_image_village;
}
