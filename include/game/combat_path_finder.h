// Finds the ways of a creature over the battlefield.
//
// Evidence: partial. The destructor 0x005FBDC0 and get_path_finder (0x005F7AD0, which knows the size 0x54) show where the queue
// and the map stand, initialize (0x0060CC00) shows the flag and the creature.
#ifndef COMBAT_PATH_FINDER_H
#define COMBAT_PATH_FINDER_H

#include "combat_path_finder_base.h"

class t_combat_creature;

class t_combat_path_finder : public t_combat_path_finder_base
{
public:
	t_combat_path_finder(t_combat_creature const& creature, bool unknown);

protected:
	virtual void generate_paths();

	t_combat_creature const* m_creature;
	bool                     m_unknown_50;
	bool                     m_unknown_51;
};

#endif
