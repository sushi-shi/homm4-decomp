// The game itself and its two additions.
//
// Evidence: the type information has the name, the values are ours. The installed one and what
// a map, a creature or an artifact needs are ints that hold one of them. With this type
// declared in installed_expansion.h the campaign editor's import_text is another function, and
// with the type in the headers of the others t_adventure_map::choose_next_month_creature is, in
// whatever header it stands.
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
