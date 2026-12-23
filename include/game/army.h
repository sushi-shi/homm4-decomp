// An army on the adventure map.
//
// Evidence: as for adventure_object.h.
#ifndef ARMY_H
#define ARMY_H

#include "actor.h"
#include "creature_array.h"

class t_army : public t_actor, public t_creature_array
{
public:
	virtual ~t_army();

	virtual t_army*           get_army();
	virtual t_army const*     get_army() const;
	virtual t_creature_array* get_creature_array();
	virtual int               get_owner_number() const;
	virtual bool              is_boat() const;

	t_creature_array& get_creatures()
	{
		return *this;
	}
	t_creature_array const& get_creatures() const
	{
		return *this;
	}
	void set_owner(int player_number);

private:
	char m_unknown_bc[0xb4];
};

#endif
