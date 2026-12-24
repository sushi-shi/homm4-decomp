// An army that stands on no map: it is read from a message of a network game, only to be shown.
#ifndef CREATURE_ARRAY_WRAPPER_H
#define CREATURE_ARRAY_WRAPPER_H

#include "adv_map_point.h"
#include "counted_object.h"
#include "creature_array.h"

class t_creature_array_wrapper : public t_creature_array, public t_counted_object
{
public:
	t_creature_array_wrapper(t_adventure_map* map, int owner_number, int movement);

	virtual t_adventure_frame* get_adventure_frame() const;
	virtual t_adventure_map*   get_map() const;
	virtual int                get_movement(bool at_sea) const;
	virtual int                get_owner_number() const;
	virtual t_adv_map_point    get_position() const;
	virtual bool               get_virtual_position(t_adv_map_point& result) const;

protected:
	int              m_movement;
	t_adv_map_point  m_position;
	t_adventure_map* m_map;
	int              m_owner_number;
};

#endif
