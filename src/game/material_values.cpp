#include "precompiled.h"

#include "material_values.h"

t_material_values::t_material_values()
	: t_static_vector<float, k_material_count>(1.0f)
{
}

t_material_array t_material_values::operator*(t_material_array const& materials) const
{
	t_material_array result;
	int              i;

	for (i = 0; i < k_material_count; i++)
		result[i] = materials[i] * (*this)[i];
	return result;
}

t_material_array& t_material_values::adjust_material_values(t_material_array& materials) const
{
	int i;

	for (i = 0; i < k_material_count; i++)
		materials[i] *= (*this)[i];
	return materials;
}
