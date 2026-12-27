// Creatures that stand in no army and in no town, for a dialog or for a message.
#ifndef CREATURE_ARRAY_WRAPPER_H
#define CREATURE_ARRAY_WRAPPER_H

#include "fixed_ints.h"
#include "adv_map_point.h"
#include "counted_object.h"
#include "creature_array.h"

// The `movement` for those who only show the creatures or let them fight. They never walk.
i32 const k_creature_array_wrapper_movement = 1000;

class t_creature_array_wrapper : public t_creature_array, public t_counted_object
{
public:
	t_creature_array_wrapper(t_adventure_map* map, i32 player_number, i32 movement);

	virtual t_adventure_frame* get_adventure_frame() const;
	virtual t_adventure_map*   get_map() const;
	virtual i32                get_movement(bool at_sea) const;
	virtual i32                get_max_movement(bool at_sea) const;
	virtual i32                get_owner_number() const;
	virtual t_adv_map_point    get_position() const;
	virtual bool               get_virtual_position(t_adv_map_point& result) const;
	void                       set_position(t_adv_map_point const& position);

protected:
	i32              m_movement; // of a day, at sea too
	t_adv_map_point  m_position;
	t_adventure_map* m_map;
	i32              m_player_number;
};

#endif
