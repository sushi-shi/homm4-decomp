// A sanctuary, in which an army is safe.
//
// Evidence: only what the players use is described.
#ifndef SANCTUARY_H
#define SANCTUARY_H

#include "creature_array.h"
#include "owned_adv_object.h"

class t_sanctuary : public t_owned_adv_object, public t_creature_array
{
public:
	t_creature_array& get_creatures()
	{
		return *this;
	}
	t_creature_array const& get_creatures() const
	{
		return *this;
	}
};

#endif
