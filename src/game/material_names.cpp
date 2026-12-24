#include "precompiled.h"

#include "material_names.h"

#include "external_string.h"
#include "va.h"

#include <assert.h>

DATA(0x00abe7c8)
static t_external_string const k_material_name[k_material_count] =
{
	t_external_string("gold"),
	t_external_string("wood"),
	t_external_string("ore"),
	t_external_string("crystal"),
	t_external_string("sulfur"),
	t_external_string("mercury"),
	t_external_string("gems")
};

VA(0x00790f10, 0x25)
std::string const& get_material_name(t_material material)
{
	assert(material >= 0 && material < k_material_count);
	return k_material_name[material];
}
