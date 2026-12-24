// The computer player on the adventure map. This header has only what the units matched so far use.
#ifndef ADVENTURE_AI_H
#define ADVENTURE_AI_H

#include "town_type.h"

class t_creature_array;

// What the computer player has worked out about armies and stacks.
class t_adv_ai_data_cache
{
public:
	int get_alignment_modifier(t_creature_array const* army, t_town_type alignment);
};

class t_adventure_ai
{
public:
	t_adv_ai_data_cache& get_cache() const
	{
		return m_cache;
	}
	void halt_movement();

private:
	char                        m_unknown_0[0x9c];
	mutable t_adv_ai_data_cache m_cache;
};

#endif
