#include "precompiled.h"

#include "town_properties.h"

#include "bitmap_group_cache.h"
#include "external_string.h"
#include "va.h"

namespace
{
	int const k_caravan_size = 140; // the smallest row that the larger pictures fit into
}

// Evidence: the debug build of 2002 has get_town_type_name of the same size after it. Complete never calls that one.
VA(0x008a8e70, 0x417)
std::string get_alignment_name(t_town_type type)
{
	DATA(0x00ad02d0)
	static std::string const s_alignment_names[k_town_type_count] = {
		t_external_string("Life.town").get(),
		t_external_string("Order.town").get(),
		t_external_string("Death.town").get(),
		t_external_string("Chaos.town").get(),
		t_external_string("Nature.town").get(),
		t_external_string("Might.town").get(),
	};

	return s_alignment_names[type];
}

VA(0x008a92b0, 0x6b8)
t_cached_ptr<t_bitmap_group> get_town_thumbnail(t_town_type type, int size)
{
	// The random town comes first.
	DATA(0x00ad0290)
	static t_bitmap_group_cache const s_tiny_towns[k_town_type_count + 1] = {
		t_bitmap_group_cache("town.random.89"),
		t_bitmap_group_cache("town.life.tiny"),
		t_bitmap_group_cache("town.order.tiny"),
		t_bitmap_group_cache("town.death.tiny"),
		t_bitmap_group_cache("town.chaos.tiny"),
		t_bitmap_group_cache("town.nature.tiny"),
		t_bitmap_group_cache("town.might.tiny"),
	};
	DATA(0x00ad0258)
	static t_bitmap_group_cache const s_caravan_towns[k_town_type_count + 1] = {
		t_bitmap_group_cache("town.random.140"),
		t_bitmap_group_cache("town.life.caravan"),
		t_bitmap_group_cache("town.order.caravan"),
		t_bitmap_group_cache("town.death.caravan"),
		t_bitmap_group_cache("town.chaos.caravan"),
		t_bitmap_group_cache("town.nature.caravan"),
		t_bitmap_group_cache("town.might.caravan"),
	};

	if (size >= k_caravan_size)
		return s_caravan_towns[type + 1].get();
	return s_tiny_towns[type + 1].get();
}
