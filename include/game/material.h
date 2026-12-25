// What a player pays with, in the order in which maps and saved games number it.
#ifndef MATERIAL_H
#define MATERIAL_H

enum t_material
{
	k_gold,
	k_wood,
	k_ore,
	k_crystal,
	k_sulfur,
	k_mercury,
	k_gems,
	k_material_count
};

// What one of each is worth in gold. For gold itself this is 1.
//
// Evidence: the name is ours. The table stands between those of mass_spell and material_pile in the
// executable, so it belongs to material_display, material_icons or material_names.
extern int const k_material_value[k_material_count];

#endif
