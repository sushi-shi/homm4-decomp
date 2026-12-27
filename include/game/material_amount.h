// Some of one material.
#ifndef MATERIAL_AMOUNT_H
#define MATERIAL_AMOUNT_H

#include "fixed_ints.h"
#include "material.h"

struct t_material_amount
{
	t_material_amount(t_material new_material = k_gold, i32 new_amount = 0)
		: material(new_material), amount(new_amount)
	{
	}

	t_material material;
	i32        amount;
};

#endif
