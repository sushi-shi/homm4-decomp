// A copy of an army that a search for ways can put on any cell.
//
// Evidence: the constructor, 0x00647dd0, and the names of the debug map.
#ifndef PATHFINDING_SUBJECT_H
#define PATHFINDING_SUBJECT_H

#include "counted_object.h"
#include "creature_array.h"

class t_pathfinding_subject : public t_creature_array, public t_counted_object
{
public:
	t_pathfinding_subject(t_adventure_map* map, int owner_number, int movement);

	void set_position(t_adv_map_point const& point);

	virtual t_adventure_map* get_map() const;
	virtual int              get_movement(bool at_sea) const;
	virtual int              get_max_movement(bool at_sea) const;
	virtual int              get_owner_number() const;
	virtual t_adv_map_point  get_position() const;
	virtual bool             get_virtual_position(t_adv_map_point& result) const;

private:
	t_adventure_map* m_map;
	int              m_movement;
	int              m_owner_number;
	t_adv_map_point  m_position;
};

#endif
