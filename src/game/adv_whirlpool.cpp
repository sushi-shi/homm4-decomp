#include "precompiled.h"

#include "adv_whirlpool.h"

#include <vector>

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "army.h"
#include "basic_dialog.h"
#include "creature_array.h"
#include "creature_type.h"
#include "hero.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "random.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	DATA(0x00a97f84)
	t_object_registration<t_adv_whirlpool> g_adv_whirlpool_registration(k_adv_object_whirlpool);

	struct t_creature_amount_pair
	{
		t_creature_type type;
		int             amount;
	};

	int const k_loss_divisor = 10; // a tenth of everything is lost
}

VA(0x00477000, 0x15e)
t_adv_whirlpool::t_adv_whirlpool(std::string const& model_name)
	: t_gateway_base(model_name)
{
}

VA(0x00477220, 0x4b1)
void t_adv_whirlpool::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                       t_adventure_frame* frame)
{
	std::vector<t_counted_ptr<t_adv_whirlpool> > whirlpools = m_map->get_whirlpools();
	std::vector<t_counted_ptr<t_adv_whirlpool> > exits;
	t_counted_ptr<t_adventure_map>               map = get_map();
	bool                                         has_space = false;
	int                                          i;

	for (i = 0; i < whirlpools.size(); i++)
	{
		if (this == whirlpools[i].get())
			continue;

		t_counted_ptr<t_adv_whirlpool> whirlpool = whirlpools[i];
		t_adv_map_point                space;
		t_creature_array const&        creatures = army->get_creatures();

		// Those without a free place next to them are used only if all are blocked.
		if (!whirlpool->find_adjacent_space(space, creatures))
		{
			if (has_space)
				continue;
		}
		else if (!has_space)
		{
			exits.clear();
			has_space = true;
		}
		exits.push_back(whirlpool);
	}
	if (exits.empty())
	{
		ok_dialog(get_text("denied"), true, get_text("name"), false);
		return;
	}

	int index = random(exits.size());

	teleport_army(*exits[index], army, frame, false, get_text("initial"),
	              bound_handler(*this, &t_adv_whirlpool::cause_damage_to_army));
}

VA(0x004776e0, 0x286)
void t_adv_whirlpool::cause_damage_to_army(t_army* army)
{
	t_creature_array&                   creatures = army->get_creatures();
	std::vector<t_creature_amount_pair> amounts;
	bool                                has_hero = false;
	int                                 i;
	int                                 j;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = creatures[i].get_hero();

		if (hero != 0 && !hero->is_dead())
		{
			int hit_points = hero->get_hit_points() - hero->get_wounds();
			int wounds = hero->get_wounds() + (hit_points + k_loss_divisor - 1) / k_loss_divisor;

			if (wounds >= hero->get_hit_points())
				wounds = hero->get_hit_points() - 1;
			hero->set_wounds(wounds);
			has_hero = true;
		}
		else
		{
			t_creature const* creature = creatures[i].get_const_creature();

			if (creature == 0)
				continue;

			t_creature_type type = creatures[i].get_creature_type();
			int             number = creatures[i].get_number();
			bool            found = false;

			for (j = 0; j < amounts.size(); j++)
			{
				if (type == amounts[j].type)
				{
					amounts[j].amount += number;
					found = true;
				}
			}
			if (!found)
			{
				t_creature_amount_pair pair;

				pair.type = type;
				pair.amount = number;
				amounts.push_back(pair);
			}
		}
	}

	bool has_survivor = false;

	for (i = 0; i < amounts.size(); i++)
	{
		int loss;

		if (amounts[i].amount > 1)
			loss = (amounts[i].amount + k_loss_divisor - 1) / k_loss_divisor;
		else
			loss = 1;
		if (loss < amounts[i].amount)
			has_survivor = true;
		else if (!has_hero && !has_survivor && i == amounts.size() - 1)
			loss = amounts[i].amount - 1;
		j = 0;
		while (j < t_creature_array::k_size && loss != 0)
		{
			// Evidence: the game takes the slot as j - 1 with j raised already, and all distances of the 2002 build agree with it.
			j++;

			int               slot = j - 1;
			t_creature const* creature = creatures[slot].get_const_creature();

			if (creature == 0)
				continue;
			if (creatures[slot].get_creature_type() != amounts[i].type)
				continue;

			int number = creatures[slot].get_number();

			if (number <= loss)
			{
				creatures.clear(slot);
				loss -= number;
			}
			else
			{
				creatures[slot].remove(loss);
				loss = 0;
			}
		}
	}
}

VA(0x00477970, 0x75)
void t_adv_whirlpool::destroy()
{
	m_map->remove_whirlpool(this);
	t_gateway_base::destroy();
}

VA(0x004779f0, 0x81)
void t_adv_whirlpool::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_gateway_base::place(map, point);
	map.add_whirlpool(this);
}
