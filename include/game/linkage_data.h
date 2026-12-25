// A random object can have the alignment of a player or of a town. This says of which.
#ifndef LINKAGE_DATA_H
#define LINKAGE_DATA_H

#include <streambuf>
#include <string>

#include "link_type.h"
#include "player_color.h"
#include "town_type.h"

class t_adventure_map;

class t_linkage_data
{
public:
	// The first six are the alignments in the order of t_town_type.
	enum t_link_alignment
	{
		k_link_life,
		k_link_order,
		k_link_death,
		k_link_chaos,
		k_link_nature,
		k_link_might,
		k_link_random, // no link, or nothing at its other end
		k_link_not_ready // the towns are not placed yet: the caller has to ask again in the next pass
	};

	t_linkage_data(bool allow_town);

	t_link_alignment get_link_alignment(t_adventure_map& map, int pass) const; // pass 0 comes before the towns
	bool             read_from_map(std::streambuf& stream);
	void             reset();

	static t_town_type      link_alignment_to_town_type(t_link_alignment alignment); // k_town_none for the last two
	static t_link_alignment town_type_to_link_alignment(t_town_type type);

private:
	bool                      m_allow_town; // a town itself cannot have the alignment of a town
	t_random_object_link_type m_link_type;
	std::string               m_town_name;
	t_player_color            m_player_color;
}; // SIZE(t_linkage_data, 0x1c)

#endif
