// The subtypes of a treasure on the adventure map.
//
// Evidence: the four keywords in get_treasure_properties at 0x461790 are in this order. The names
// are ours, after them.
#ifndef TREASURE_SUBTYPE_H
#define TREASURE_SUBTYPE_H

enum t_treasure_subtype
{
	k_travelers_backpack_subtype,
	k_mages_chest_subtype,
	k_treasure_chest_subtype,
	k_sea_chest_subtype
};

#endif
