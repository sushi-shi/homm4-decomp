#include "stdafx.h"

#include "portrait_ids.h"

#include "default_heroes.h"
#include "enum_operators.h"

VA(0x00618310, 0x2ac)
std::vector<int> const& get_portrait_ids(t_hero_class hero_class, bool is_male)
{
	static std::vector<int> portrait_ids[k_hero_class_basic_count][2];
	static bool             is_initialized = false;

	if (!is_initialized)
	{
		t_default_hero_list hero_list;

		for (t_hero_class current_class = k_hero_class_knight; current_class < k_hero_class_basic_count;
		     enum_incr(current_class))
		{
			for (int male = 0; male < 2; male++)
			{
				std::vector<t_default_hero> heroes;

				hero_list.get_unused(current_class, male != 0).swap(heroes);

				std::vector<int>& ids = portrait_ids[current_class][male];

				ids.resize(heroes.size());

				std::vector<t_default_hero>::const_iterator const end = heroes.end();
				std::vector<int>::iterator                        id = ids.begin();

				for (std::vector<t_default_hero>::const_iterator hero = heroes.begin(); hero != end; ++hero, ++id)
					*id = hero->portrait_id;
			}
		}
		is_initialized = true;
	}
	return portrait_ids[hero_class][is_male];
}
