// The game itself and its two additions.
//
// Evidence: the type information has the name, the values are ours. The installed one and what
// a map, a creature or an artifact needs are ints here that hold one of them. That is chosen, not
// proven: tried with the type, t_adventure_map::m_expansion and the installed one in the campaign
// editor's map give the same code.
#ifndef EXPANSION_VERSION_H
#define EXPANSION_VERSION_H

enum t_expansion_version
{
	k_original_game,
	k_gathering_storm,
	k_winds_of_war,
	k_expansion_version_count
};

#endif
