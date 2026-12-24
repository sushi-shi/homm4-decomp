// What stands on the adventure map, belongs to a player and can hold a garrison: a mine or a garrison.
//
// Evidence: only what the players use is described.
#ifndef OWNABLE_GARRISONABLE_ADV_OBJECT_H
#define OWNABLE_GARRISONABLE_ADV_OBJECT_H

#include "creature_array.h"
#include "owned_adv_object.h"

class t_ownable_garrisonable_adv_object : public t_owned_adv_object, public t_creature_array
{
public:
	bool can_remove_garrison() const
	{
		return m_can_remove_garrison;
	}
	t_creature_array& get_garrison()
	{
		return *this;
	}
	t_creature_array const& get_garrison() const
	{
		return *this;
	}

private:
	char m_unknown_9c[0x40];
	bool m_can_remove_garrison; // the owner may take the creatures away
};

#endif
