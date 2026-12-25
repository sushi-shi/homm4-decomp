#include "precompiled.h"

#include "adv_object_icon_type.h"

#include "adv_object_type.h"
#include "elements_of.h"
#include "material.h"
#include "va.h"

namespace
{
	// One picture for the kind of object, or one for each of its subtypes.
	struct t_adv_object_type_info
	{
		t_adv_object_type_info()
			: icon_type(k_adv_object_icon_none), subtype_icon_types(0)
		{
		}

		t_adv_object_icon_type        icon_type;
		t_adv_object_icon_type const* subtype_icon_types;
	};

	struct t_type_icon
	{
		t_adv_object_type      type;
		t_adv_object_icon_type icon_type;
	};

	t_type_icon const k_type_icons[] = {
		{k_adv_object_artifact, k_adv_object_icon_artifact},
		{k_adv_object_creature_dwelling, k_adv_object_icon_creature_dwelling},
		{k_adv_object_gateway, k_adv_object_icon_teleporter},
		{k_adv_object_teleporter_entrance, k_adv_object_icon_teleporter},
		{k_adv_object_teleporter_exit, k_adv_object_icon_teleporter},
		{k_adv_object_subterranean_gate, k_adv_object_icon_subterranean_gate},
		{k_adv_object_town, k_adv_object_icon_town},
	};

	t_adv_object_icon_type const k_mine_icons[k_material_count] = {
		k_adv_object_icon_gold_mine,      k_adv_object_icon_sawmill,     k_adv_object_icon_ore_pit,
		k_adv_object_icon_crystal_cavern, k_adv_object_icon_sulfur_dune, k_adv_object_icon_alchemist_lab,
		k_adv_object_icon_gem_pond,
	};

	t_adv_object_icon_type const k_material_icons[k_material_count] = {
		k_adv_object_icon_gold,   k_adv_object_icon_wood,    k_adv_object_icon_ore, k_adv_object_icon_crystal,
		k_adv_object_icon_sulfur, k_adv_object_icon_mercury, k_adv_object_icon_gems,
	};

	typedef t_adv_object_type_info const t_adv_object_type_info_table[k_adv_object_type_count];

	t_adv_object_type_info_table& get_adv_object_type_info_table()
	{
		DATA(0x00a8f168)
		static t_adv_object_type_info table[k_adv_object_type_count];
		DATA(0x00a8f4b1)
		static bool is_initialized = false;

		if (!is_initialized)
		{
			int i;

			for (i = 0; i < ELEMENTS_OF(k_type_icons); i++)
			{
				t_type_icon const& type_icon = k_type_icons[i];

				table[type_icon.type].icon_type = type_icon.icon_type;
			}
			table[k_adv_object_material_pile].subtype_icon_types = k_material_icons;
			table[k_adv_object_mine].subtype_icon_types = k_mine_icons;
			table[k_adv_object_abandoned_mine].subtype_icon_types = k_mine_icons;
			table[k_adv_object_vein].subtype_icon_types = k_mine_icons;
			is_initialized = true;
		}
		return table;
	}
}

VA(0x0044b790, 0xc5)
t_adv_object_icon_type get_icon_type(t_qualified_adv_object_type const& type)
{
	DATA(0x00a8f160)
	static t_adv_object_type_info_table& type_info_table = get_adv_object_type_info_table();
	t_adv_object_type_info const&         info = type_info_table[type.get()];

	if (info.subtype_icon_types == 0)
		return info.icon_type;
	return info.subtype_icon_types[type.major_subtype()];
}
