// Some of one material.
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
};

#endif
