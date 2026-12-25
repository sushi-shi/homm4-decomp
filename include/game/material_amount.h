// Some of one material.
//
// Evidence: the debug map has the constructor in weekly_generator and adv_windmill. The names
// of the members are ours.
#ifndef MATERIAL_AMOUNT_H
#define MATERIAL_AMOUNT_H

#include "material.h"

struct t_material_amount
{
	t_material_amount(t_material new_material = k_gold, int new_amount = 0)
		: material(new_material), amount(new_amount)
	{
	}

	t_material material;
	int        amount;
}; // SIZE(t_material_amount, 0x8)

#endif
