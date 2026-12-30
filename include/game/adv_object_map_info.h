// What an object of the adventure map knows about the map around it, its owner and what else it is.
//
// The functions answer for an object that is none of these things and stands on no map.
#ifndef ADV_OBJECT_MAP_INFO_H
#define ADV_OBJECT_MAP_INFO_H

#include "fixed_ints.h"
#include "adv_map_point.h"

class t_adventure_ai;
class t_adventure_frame;
class t_adventure_map;
class t_adventure_object;
class t_army;
class t_creature_array;
class t_ownable_garrisonable_adv_object;
class t_player;
class t_town;

enum t_town_image_level : i32;

// The number of a player in the list of the map, where there is none: the owner of what no player
// owns, or the next human player if there is no other. k_player_none is a color.
i32 const k_no_player_number = -1;

class t_adv_object_map_info
{
public:
	virtual t_adventure_ai const*              get_ai() const;
	virtual t_army*                            get_army();
	virtual t_army const*                      get_army() const;
	virtual t_adventure_frame*                 get_adventure_frame() const;
	virtual t_adventure_object*                get_adventure_object();
	virtual t_town_image_level                 get_castle_level() const;
	virtual t_creature_array*                  get_creature_array();
	virtual t_adventure_map*                   get_map() const;
	virtual t_ownable_garrisonable_adv_object* get_ownable_garrison();
	virtual i32                                get_owner_number() const;
	virtual t_adv_map_point                    get_position() const;
	virtual t_town*                            get_town();
	virtual bool                               get_virtual_position(t_adv_map_point& result) const;
	virtual bool                               is_actor() const;
	virtual bool                               is_boat() const;

	t_player* get_owner() const; // NULL for what no player owns
	bool      is_local_human() const;

protected:
	~t_adv_object_map_info()
	{
	}
};

#endif
