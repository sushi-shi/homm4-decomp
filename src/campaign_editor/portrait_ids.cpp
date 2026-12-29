#include "precompiled.h"

#include "portrait_ids.h"

#include "default_heroes.h"

std::vector<i32> const& get_portrait_ids(t_hero_class hero_class, bool is_male)
{
	static std::vector<i32> portrait_ids[k_hero_class_basic_count][2];
	static bool             is_initialized = false;

	if (!is_initialized)
	{
		t_default_hero_list hero_list;

		for (i32 i = 0; i < k_hero_class_basic_count; i++)
		{
			for (i32 j = 0; j < 2; j++)
			{
				std::vector<t_default_hero> heroes;

				hero_list.get_unused(static_cast<t_hero_class>(i), j != 0).swap(heroes);

				std::vector<i32>& ids = portrait_ids[i][j];

				ids.resize(heroes.size());

				std::vector<t_default_hero>::const_iterator const end = heroes.end();
				std::vector<i32>::iterator                        id = ids.begin();

				for (std::vector<t_default_hero>::const_iterator hero = heroes.begin(); hero != end; ++hero, ++id)
					*id = hero->portrait_id;
			}
		}
		is_initialized = true;
	}
	return portrait_ids[hero_class][is_male];
}
