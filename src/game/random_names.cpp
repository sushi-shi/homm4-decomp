#include "precompiled.h"

#include "random_names.h"

#include "adv_object_type.h"
#include "cached_ptr.h"
#include "elements_of.h"
#include "pointer_cache.h"
#include "string_insensitive_compare.h"
#include "string_vector.h"
#include "table.h"
#include "town_type.h"

#include <assert.h>

namespace
{
	// The columns of the table, which has no headings: a list, and a name that belongs to it.
	enum t_random_name_column : i32
	{
		k_column_list,
		k_column_name
	};

	t_pointer_cache<t_table> g_random_names_table("random_names");

	i32 const k_any_subtype = -1; // the list is for all objects of the type

	struct t_type_string
	{
		t_type_string(t_adv_object_type new_type, i32 new_subtype, std::string new_name)
			: type(new_type), subtype(new_subtype), name(new_name)
		{
		}

		t_adv_object_type type;
		i32               subtype; // or k_any_subtype
		std::string       name;    // in the first column of the table
	};
}

static t_type_string const k_type_strings[] =
{
	t_type_string(k_adv_object_town, k_town_life, "life_town"),
	t_type_string(k_adv_object_town, k_town_death, "death_town"),
	t_type_string(k_adv_object_town, k_town_order, "order_town"),
	t_type_string(k_adv_object_town, k_town_nature, "nature_town"),
	t_type_string(k_adv_object_town, k_town_chaos, "chaos_town"),
	t_type_string(k_adv_object_town, k_town_might, "might_town"),
	t_type_string(k_adv_object_teleporter_entrance, k_any_subtype, "Teleporter_Entrance"),
	t_type_string(k_adv_object_teleporter_exit, k_any_subtype, "Teleporter_Exit"),
	t_type_string(k_adv_object_ferry, k_any_subtype, "Ferry"),
	t_type_string(k_adv_object_gateway, k_any_subtype, "Gateway"),
};
static i32 const k_type_string_count = ELEMENTS_OF(k_type_strings);

i32 get_random_name_list_index(t_qualified_adv_object_type const& type)
{
	i32 i = 0;

	while (i < k_type_string_count
        && !(k_type_strings[i].type == type.get()
             && (k_type_strings[i].subtype == k_any_subtype || k_type_strings[i].subtype == type.major_subtype())))
		i++;
	if (i == k_type_string_count)
		return -1;
	return i;
}

t_string_vector const& get_random_name_list(i32 index)
{
	static t_string_vector s_lists[k_type_string_count];
	static bool            s_initialized = false;

	if (!s_initialized)
	{
		s_initialized = true;

		t_cached_ptr<t_table>   table = g_random_names_table.get();
		t_table::const_iterator row;

		for (row = table->begin(); row != table->end(); row++)
		{
			for (i32 i = 0; i < k_type_string_count; i++)
			{
				if (string_insensitive_compare((*row)[k_column_list], k_type_strings[i].name) == 0)
					s_lists[i].push_back((*row)[k_column_name]);
			}
		}
	}
	assert(index >= 0 && index < k_type_string_count);
	return s_lists[index];
}
