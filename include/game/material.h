// What a player pays with, in the order in which maps and saved games number it.
#ifndef MATERIAL_H
#define MATERIAL_H

#include "fixed_ints.h"

enum t_material : i32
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
extern i32 const k_material_value[k_material_count];

#endif
