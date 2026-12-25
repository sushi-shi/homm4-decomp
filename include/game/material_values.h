// What each material is worth, as a factor for amounts of it.
#ifndef MATERIAL_VALUES_H
#define MATERIAL_VALUES_H

#include "material.h"
#include "material_array.h"
#include "static_vector.h"

// Starts with 1 for every material.
class t_material_values : public t_static_vector<float, k_material_count>
{
public:
	t_material_values();

	t_material_array  operator*(t_material_array const& materials) const;
	// Multiplies the amounts themselves.
	t_material_array& adjust_material_values(t_material_array& materials) const;
}; // SIZE(t_material_values, 0x1c)

#endif
