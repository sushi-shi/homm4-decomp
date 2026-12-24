#include "precompiled.h"

#include "material_values.h"

#include "va.h"

VA(0x00792010, 0x1b)
t_material_values::t_material_values()
	: t_static_vector<float, k_material_count>(1.0f)
{
}

VA(0x00792030, 0x55)
t_material_array t_material_values::operator*(t_material_array const& materials) const
{
	t_material_array result;
	int              i;

	for (i = 0; i < k_material_count; i++)
		result[i] = materials[i] * (*this)[i];
	return result;
}

VA(0x00792090, 0x2e)
t_material_array& t_material_values::adjust_material_values(t_material_array& materials) const
{
	int i;

	for (i = 0; i < k_material_count; i++)
		materials[i] *= (*this)[i];
	return materials;
}
