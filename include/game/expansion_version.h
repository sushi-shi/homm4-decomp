// The game itself and its two additions.
//
// Evidence: the type information has the name, the values are ours. What a map, a creature or an
// artifact needs is an int that holds one of them: with this type declared in their headers the
// compiler makes another t_adventure_map::choose_next_month_creature, in whatever header it stands.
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
