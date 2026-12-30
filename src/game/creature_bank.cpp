#include "precompiled.h"

#include "creature_bank.h"

#include <algorithm>
#include <stdlib.h>
#include <string.h>

#include "adventure_ai.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "army.h"
#include "artifact_effect.h"
#include "artifact_properties.h"
#include "basic_dialog.h"
#include "combat_context_adv_object.h"
#include "combat_side.h"
#include "creature_traits.h"
#include "default_artifacts.h"
#include "estimate_outcome.h"
#include "hero_keyword_replacer.h"
#include "material.h"
#include "minimum_maximum.h"
#include "mouse_event.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "pointer_cache.h"
#include "random.h"
#include "random_monster_experience.h"
#include "run_combat.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"
#include "table.h"

namespace
{
	t_object_registration<t_creature_bank> registration(k_adv_object_creature_bank);

	i32 const k_version_with_patrol = 3; // and with the place of the creatures
	i32 const k_version_with_creature_array_version = 4;
	i32 const k_version = k_version_with_creature_array_version;
	i32 const k_days_after_defeat = 28;
	i32 const k_maximum_start_days = 35;
	i32 const k_gold_unit = 250;

	float const k_maximum_loss = 0.95f;
	double const k_value_of_experience = 3.0;

	// The artifacts of a reward in the order of their values.
	enum t_reward_artifact_type : i32
	{
		k_reward_parchment_1,
		k_reward_parchment_2,
		k_reward_potion,
		k_reward_item,
		k_reward_scroll_1,
		k_reward_parchment_3,
		k_reward_scroll_2,
		k_reward_parchment_4,
		k_reward_scroll_3,
		k_reward_treasure,
		k_reward_parchment_5,
		k_reward_scroll_4,
		k_reward_minor,
		k_reward_scroll_5,
		k_reward_major,
		k_reward_artifact_type_count
	};

	i32 const k_reward_artifact_value[k_reward_artifact_type_count] = {
		250, 450, 500, 500, 500, 800, 900, 1500, 1600, 2000, 2500, 3000, 4000, 5000, 8000,
	};

	// The columns of the table, after its titles: "Initial" and "Per Day" of each creature,
	// "Initial" and "Added" of the reward, and "Artifact Maximums" with their "Total".
	enum
	{
		k_column_keyword,
		k_column_creatures, // for each kind those of t_bank_creature_column
		k_columns_of_creature = 3,
		k_creature_kinds = 3,
		k_column_initial_materials = k_column_creatures + k_columns_of_creature * k_creature_kinds,
		k_column_initial_artifacts = k_column_initial_materials + k_material_count,
		k_column_added_materials,
		k_column_added_artifacts = k_column_added_materials + k_material_count,
		k_column_parchments,
		k_column_scrolls,
		k_column_potions,
		k_column_items,
		k_column_treasures,
		k_column_minors,
		k_column_majors,
		k_column_total
	};

	// What the table has for each kind of creature: the number at the start, the growth in a day
	// and the creature.
	enum t_bank_creature_column : i32
	{
		k_creature_column_initial,
		k_creature_column_per_day,
		k_creature_column_keyword
	};

	struct t_bank_traits
	{
		std::vector<t_creature_type> creatures;
		std::vector<i32>             initial_counts;
		std::vector<i32>             growth; // in a day; k_creature_unit is one creature
		// The shares of the materials and of the artifacts in the reward that the bank begins with
		// and in what is added to it.
		t_material_array initial_materials;
		t_material_array added_materials;
		i32              initial_artifacts;
		i32              added_artifacts;
		i32              value; // of the initial reward
		i32              maximum[k_reward_artifact_type_count];
		i32              maximum_artifacts; // of all kinds together
	};

	class t_bank_traits_table
	{
	public:
		t_bank_traits_table();

		t_bank_traits const& operator[](t_creature_bank_type type) const
		{
			return m_traits[type];
		}

	private:
		t_bank_traits m_traits[k_bank_type_count];
	};

	t_bank_traits_table::t_bank_traits_table()
	{
		t_pointer_cache<t_table> cache("creature_banks");
		t_cached_ptr<t_table>    table = cache.get();
		t_table::iterator        row;
		t_creature_type          creature;

		row = table->begin();
		row++;
		row++;
		for (; row != table->end(); row++)
		{
			t_string_vector const& cells = *row;

			if (cells[k_column_keyword].empty())
				continue;

			t_creature_bank_type type = get_creature_bank_type(cells[k_column_keyword]);
			i32                  i;

			if (type < 0)
				continue;

			t_bank_traits& traits = m_traits[type];

			for (i = 0; i < k_creature_kinds; i++)
			{
				creature = get_creature(cells[k_column_creatures + i * k_columns_of_creature + k_creature_column_keyword]);

				if (creature == k_creature_none)
					continue;
				traits.creatures.push_back(creature);

				i32 number = atoi(cells[k_column_creatures + i * k_columns_of_creature + k_creature_column_initial].c_str());

				traits.initial_counts.push_back(number);

				double growth = atof(cells[k_column_creatures + i * k_columns_of_creature + k_creature_column_per_day].c_str());

				number = growth * k_creature_unit;
				traits.growth.push_back(number);
			}
			for (i = 0; i < k_material_count; i++)
			{
				traits.initial_materials[i] = atoi(cells[k_column_initial_materials + i].c_str());
				traits.added_materials[i] = atoi(cells[k_column_added_materials + i].c_str());
			}
			traits.initial_artifacts = atoi(cells[k_column_initial_artifacts].c_str());
			traits.added_artifacts = atoi(cells[k_column_added_artifacts].c_str());

			i32 parchments = atoi(cells[k_column_parchments].c_str());
			i32 scrolls = atoi(cells[k_column_scrolls].c_str());

			traits.maximum[k_reward_parchment_1] = parchments;
			traits.maximum[k_reward_parchment_2] = parchments;
			traits.maximum[k_reward_parchment_3] = parchments;
			traits.maximum[k_reward_parchment_4] = parchments;
			traits.maximum[k_reward_parchment_5] = parchments;
			traits.maximum[k_reward_scroll_1] = scrolls;
			traits.maximum[k_reward_scroll_2] = scrolls;
			traits.maximum[k_reward_scroll_3] = scrolls;
			traits.maximum[k_reward_scroll_4] = scrolls;
			traits.maximum[k_reward_scroll_5] = scrolls;
			traits.maximum[k_reward_potion] = atoi(cells[k_column_potions].c_str());
			traits.maximum[k_reward_item] = atoi(cells[k_column_items].c_str());
			traits.maximum[k_reward_treasure] = atoi(cells[k_column_treasures].c_str());
			traits.maximum[k_reward_minor] = atoi(cells[k_column_minors].c_str());
			traits.maximum[k_reward_major] = atoi(cells[k_column_majors].c_str());
			traits.maximum_artifacts = atoi(cells[k_column_total].c_str());

			i32 value = 0;

			for (i = 0; i < traits.creatures.size(); i++)
				value += ::get_traits(traits.creatures[i]).experience * traits.initial_counts[i];
			// 1000 for every bank, however few creatures it has.
			value = value * k_value_of_experience + 1000.0;
			traits.value = value;
		}
	}
}

static inline t_bank_traits const& get_traits(t_creature_bank_type type)
{
	static t_bank_traits_table table;

	return table[type];
}

t_creature_bank::t_creature_bank(t_stationary_adventure_object const& other)
	: t_stationary_adventure_object(other)
{
	m_type = static_cast<t_creature_bank_type>(get_major_subtype());
	m_empty_days = 0;
	m_value = 0;

	t_bank_traits const& traits = get_traits(m_type);
	t_creature_pair      pair;
	i32                  i;

	for (i = 0; i < traits.creatures.size(); i++)
	{
		pair.type = traits.creatures[i];
		pair.amount = 0;
		m_growth.push_back(pair);
	}
}

// A visit by an owned army: the bank is marked as visited by that player, and an empty one only
// says so. A human is asked whether to attack; the guards are named with rough numbers unless the
// player's information about the bank is advanced or better, and from expert on the estimated
// outcome of the fight is added. A computer player is not asked and fights at once. The music stops
// for the bank's sound and comes back after the question.
void t_creature_bank::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                       t_adventure_frame* frame)
{
	i32 player_number = army->get_owner_number();

	if (player_number < 0)
		return;

	t_sound_cache music = get_music_playing();

	if (!army->get_owner()->is_computer())
	{
		stop_music();
		get_dialog_sound(k_dialog_sound_creature_bank)->play(get_sound_volume());
	}
	if (player_number >= m_visited.size())
		m_visited.insert(m_visited.end(), player_number - m_visited.size() + 1, false);

	bool is_human = !army->get_owner()->is_computer();

	m_visited[player_number] = true;

	if (empty())
	{
		if (is_human)
			ok_dialog(get_text("empty"), get_dialog_bottom(point));
		if (!army->get_owner()->is_computer())
			play_music(music);
		return;
	}

	std::string             text;
	t_hero_keyword_replacer replacer;

	if (is_human)
	{
		t_skill_mastery level = get_information_level();

		replacer.add_creatures(*this, level < k_mastery_advanced);
		text = replacer(get_text("initial"));

		t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(NULL);

		if (level >= k_mastery_expert)
			text += "  " + get_outcome_text(*this);
		dialog->set_text(text);
		dialog->add_creatures(*this, level < k_mastery_advanced);
		dialog->add_cancel_button();
		dialog->add_ok_button();
		dialog->set_default_result(t_basic_dialog::k_result_cancel);
		dialog->set_title(get_name());
		dialog->open(get_dialog_bottom(point));
		if (dialog->run_modal() == t_basic_dialog::k_result_cancel)
		{
			if (!army->get_owner()->is_computer())
				play_music(music);
			return;
		}
		if (!army->get_owner()->is_computer())
			play_music(music);
	}

	t_counted_ptr<t_combat_context> context;

	context = new t_combat_context_adv_object(army, this, point, NULL, NULL);
	run_combat(*context, false, false);
}

// Retail bug: m_value stays. So the first creature that comes to the empty bank stands in front of
// the whole old reward again: a bandit camp has one bandit and at least 1500 gold a month later.
void t_creature_bank::on_combat_end(t_army* army, t_combat_result result, t_creature_array* losses, t_adventure_frame* frame)
{
	frame->update_army(army);
	if (attacker_lost(result))
		return;

	t_player* player = army->get_owner();

	player->gain(m_materials);
	for (i32 i = 0; i < m_artifacts.size(); i++)
		army->add(m_artifacts[i]);
	if (!player->is_computer())
	{
		t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(NULL);
		t_hero_keyword_replacer       replacer;
		std::string                   text;
		i32                           i;

		replacer.add_creatures(losses[k_combat_side_defender], true); // those of the defender
		replacer.add_artifacts(m_artifacts);
		replacer.add_materials(m_materials);
		for (i = 0; i < k_material_count; i++)
		{
			if (m_materials[i] > 0)
				dialog->add_material(static_cast<t_material>(i), m_materials[i], true, false);
		}
		for (i = 0; i < m_artifacts.size(); i++)
			dialog->add_artifact(m_artifacts[i], 1, false);
		text = replacer(get_text("defeat"));
		dialog->set_text(text);
		dialog->add_ok_button();
		dialog->set_title(get_name());
		dialog->open(get_dialog_bottom(army->get_position()));
		dialog->run_modal();
	}
	clear();
	m_artifacts.clear();
	m_materials.set(0);
#if HOMM4_FIX_BUGS
	// The reward is gone with the guards. add_value() counts what comes after them.
	m_value = 0;
#endif
	m_empty_days = k_days_after_defeat;
}

void t_creature_bank::initialize(t_adventure_map& map)
{
	t_stationary_adventure_object::initialize(map);
	reset();
	add_value(random(0, k_maximum_start_days), map);
	t_creature_array::initialize();
	map.cache_adventure_object_state(this);
}

bool t_creature_bank::preplacement(t_adventure_map& map, i32 pass)
{
	return false;
}

void t_creature_bank::read_postplacement(t_adventure_map& map)
{
	t_stationary_adventure_object::read_postplacement(map);
	t_creature_array::read_postplacement(map);
}

void t_creature_bank::reset()
{
	t_bank_traits const& traits = get_traits(m_type);
	i32                  i;

	clear();
	for (i = 0; i < traits.creatures.size(); i++)
	{
		m_growth[i].amount = 0;
		add(m_growth[i].type, traits.initial_counts[i]);
	}
	m_value = traits.value;
	m_visited.clear();
	set_reward();
}

void t_creature_bank::on_event_record_start()
{
	t_stationary_adventure_object::on_event_record_start();
	if (m_map != NULL && m_map->get_saved_game_version() >= 0
     && m_map->get_saved_game_version() < k_saved_game_version_with_object_states)
		m_map->cache_adventure_object_state(this);
}

void t_creature_bank::process_new_day()
{
	if (m_empty_days > 0)
		m_empty_days--;
	else
		add_value(1, *get_map());
}

void t_creature_bank::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	bool            is_visited = false;
	i32             player_number = get_map()->get_local_player_number();
	std::string     text;
	t_skill_mastery level = get_information_level();

	if (player_number >= m_visited.size())
		m_visited.insert(m_visited.end(), player_number - m_visited.size() + 1, false);
	if (level >= k_mastery_basic)
		m_visited[player_number] = true;
	if (player_number < m_visited.size())
		is_visited = m_visited[player_number];
	if (!is_visited)
		text = get_text("help");
	else if (empty())
		text = get_text("help_empty");
	else
	{
		t_hero_keyword_replacer replacer;

		replacer.add_creatures(*this, level < k_mastery_advanced);
		text = replacer(get_text("help_visited"));
		if (level >= k_mastery_expert)
			text += "  " + get_outcome_text(*this);
	}
	show_popup_text(text, event.screen_point);
}

t_reward_artifact_type get_artifact_type(t_artifact const& artifact, bool has_potions)
{
	t_artifact_type type = artifact.get_icon();

	if (get_slot(type) == k_artifact_slot_potion && has_potions)
		return k_reward_potion;
	if (type == k_artifact_parchment)
	{
		t_artifact_effect_list const& effects = artifact.get_effects();

		switch ((*effects.front()).get_level())
		{
		case 1:
			return k_reward_parchment_1;
		case 2:
			return k_reward_parchment_2;
		case 3:
			return k_reward_parchment_3;
		case 4:
			return k_reward_parchment_4;
		case 5:
			return k_reward_parchment_5;
		}
	}
	if (type == k_artifact_scroll)
	{
		t_artifact_effect_list const& effects = artifact.get_effects();

		switch ((*effects.front()).get_level())
		{
		case 1:
			return k_reward_scroll_1;
		case 2:
			return k_reward_scroll_2;
		case 3:
			return k_reward_scroll_3;
		case 4:
			return k_reward_scroll_4;
		case 5:
			return k_reward_scroll_5;
		}
	}
	switch (artifact.get_level())
	{
	case k_artifact_item:
		return k_reward_item;
	case k_artifact_treasure:
		return k_reward_treasure;
	case k_artifact_minor:
		return k_reward_minor;
	case k_artifact_major:
		return k_reward_major;
	}
	return k_reward_major;
}

i32 t_creature_bank::create_artifacts(i32 value)
{
	t_bank_traits const& traits = get_traits(m_type);
	i32                  counts[k_reward_artifact_type_count];
	i32                  rest = value;
	i32                  count;
	i32                  i;
	bool                 changed;

	for (i = 0; i < k_reward_artifact_type_count; i++)
		counts[i] = 0;
	// As many of each kind as the value allows, the dear ones first.
	do
	{
		i32 all_values = 0;

		count = 0;

		i32 used_value = 0;

		for (i = 0; i < k_reward_artifact_type_count; i++)
		{
			if (traits.maximum[i] > counts[i])
				all_values += k_reward_artifact_value[i];
		}
		changed = false;
		for (i = k_reward_artifact_type_count - 1; i >= 0; i--)
		{
			if (traits.maximum[i] > counts[i])
			{
				i32 added = rest / all_values;

				if (added > traits.maximum[i] - counts[i])
					added = traits.maximum[i] - counts[i];
				if (added > 0)
				{
					counts[i] += added;
					rest -= added * k_reward_artifact_value[i];
					changed = true;
				}
				all_values -= k_reward_artifact_value[i];
			}
			count += counts[i];
			used_value += counts[i] * k_reward_artifact_value[i];
		}
		rest = value - used_value;
	} while (changed && rest > 0);

	i32 cheapest = -1;

	// Then the cheapest ones are given for dearer ones.
	i32 maximum_count = traits.maximum_artifacts;

	while (count > maximum_count || rest > 0)
	{
		if (count >= maximum_count)
		{
			for (cheapest = 0; cheapest < k_reward_artifact_type_count; cheapest++)
			{
				if (counts[cheapest] > 0)
					break;
			}
			if (cheapest == k_reward_artifact_type_count)
				break;

			i32 removed = count - maximum_count;

			if (removed < 1)
				removed = 1;
			if (removed > counts[cheapest])
				removed = counts[cheapest];
			counts[cheapest] -= removed;
			count -= removed;
			rest += removed * k_reward_artifact_value[cheapest];
			if (count >= maximum_count)
				continue;
		}
		// Retail bug: the comparison with the maximum is the wrong way round. No kind has more than
		// its maximum, so nothing is given for the ones taken away.
		for (i = k_reward_artifact_type_count - 1; i >= 0; i--)
		{
			// Ours, not proven: the continue here.
			if (k_reward_artifact_value[i] > rest)
				continue;
			if (traits.maximum[i] < counts[i])
				break;
		}
		if (i < 0)
			break;
		counts[i]++;
		count++;
		rest -= k_reward_artifact_value[i];
		if (i <= cheapest)
			break;
	}
	create_artifacts(counts);
	return value - rest;
}

// Makes the stored artifacts agree with the wanted number of each kind of reward. Artifacts the
// bank already holds are kept as long as their kind still has room; the others go back to the map's
// pool. Then the missing ones are drawn at random. A scroll of level N is drawn like a parchment of
// level N; only the artifact made from the spell differs.
void t_creature_bank::create_artifacts(i32* counts)
{
	t_bank_traits const& traits = get_traits(m_type);
	bool                 has_potions = traits.maximum[k_reward_potion] > 0;
	i32                  current[k_reward_artifact_type_count];
	i32                  i;

	memset(current, 0, sizeof(current));
	for (i = 0; i < m_artifacts.size();)
	{
		t_reward_artifact_type type = get_artifact_type(m_artifacts[i], has_potions);

		if (current[type] < counts[type])
		{
			current[type]++;
			i++;
			continue;
		}
		get_map()->reuse(m_artifacts[i].get_icon());
		m_artifacts.erase(m_artifacts.begin() + i);
	}
	for (i = 0; i < k_reward_artifact_type_count; i++)
	{
		while (current[i] < counts[i])
		{
			t_artifact_type artifact;
			t_spell         spell;

			switch (i)
			{
			case k_reward_potion:
				artifact = get_map()->get_random_potion();
				m_artifacts.push_back(get_default_artifact(artifact));
				break;
			case k_reward_item:
				artifact = get_map()->get_random_artifact(k_artifact_item);
				m_artifacts.push_back(get_default_artifact(artifact));
				break;
			case k_reward_treasure:
				artifact = get_map()->get_random_artifact(k_artifact_treasure);
				m_artifacts.push_back(get_default_artifact(artifact));
				break;
			case k_reward_minor:
				artifact = get_map()->get_random_artifact(k_artifact_minor);
				m_artifacts.push_back(get_default_artifact(artifact));
				break;
			case k_reward_major:
				artifact = get_map()->get_random_artifact(k_artifact_major);
				m_artifacts.push_back(get_default_artifact(artifact));
				break;
			case k_reward_parchment_1:
				spell = get_map()->get_random_parchment(1);
				m_artifacts.push_back(get_parchment(spell));
				break;
			case k_reward_parchment_2:
				spell = get_map()->get_random_parchment(2);
				m_artifacts.push_back(get_parchment(spell));
				break;
			case k_reward_parchment_3:
				spell = get_map()->get_random_parchment(3);
				m_artifacts.push_back(get_parchment(spell));
				break;
			case k_reward_parchment_4:
				spell = get_map()->get_random_parchment(4);
				m_artifacts.push_back(get_parchment(spell));
				break;
			case k_reward_parchment_5:
				spell = get_map()->get_random_parchment(5);
				m_artifacts.push_back(get_parchment(spell));
				break;
			case k_reward_scroll_1:
				spell = get_map()->get_random_parchment(1);
				m_artifacts.push_back(get_scroll_artifact(spell));
				break;
			case k_reward_scroll_2:
				spell = get_map()->get_random_parchment(2);
				m_artifacts.push_back(get_scroll_artifact(spell));
				break;
			case k_reward_scroll_3:
				spell = get_map()->get_random_parchment(3);
				m_artifacts.push_back(get_scroll_artifact(spell));
				break;
			case k_reward_scroll_4:
				spell = get_map()->get_random_parchment(4);
				m_artifacts.push_back(get_scroll_artifact(spell));
				break;
			case k_reward_scroll_5:
				spell = get_map()->get_random_parchment(5);
				m_artifacts.push_back(get_scroll_artifact(spell));
				break;
			}
			current[i]++;
		}
	}
}

void t_creature_bank::add_value(i32 days, t_adventure_map& map)
{
	t_bank_traits const& traits = get_traits(m_type);
	bool                 changed = false;
	i32                  i;

	for (i = 0; i < m_growth.size(); i++)
	{
		m_growth[i].amount += traits.growth[i] * days * get_monster_difficulty(map.get_player_difficulty());
		if (m_growth[i].amount >= k_creature_unit)
		{
			i32 count = m_growth[i].amount >> 8;

			add(m_growth[i].type, count);
			m_growth[i].amount &= 0xff;
			m_value += ::get_traits(m_growth[i].type).experience * count * k_value_of_experience;
			changed = true;
		}
	}
	if (changed)
		set_reward();
}

// Retail bug: a lair and a pyramid have no materials at the start, only artifacts. What the
// artifacts leave of the value of the start is lost: 1560 of 4060 gold in a new lair.
void t_creature_bank::set_reward()
{
	i32                  initial_shares = 0;
	i32                  added_shares = 0;
	t_bank_traits const& traits = get_traits(m_type);
	i32                  initial_value = traits.value;
#if HOMM4_FIX_BUGS
	// A bank that fills again after its defeat is worth less than a new one at first. Its reward
	// is then that share of a new one's, and nothing while it is worth nothing.
	if (m_value <= 0)
		return;
	if (initial_value > m_value)
		initial_value = m_value;
#endif
	i32                  added_value = m_value - initial_value;

	initial_shares = traits.initial_artifacts + traits.initial_materials.get_sum();
	added_shares = traits.added_materials.get_sum();
	if (traits.maximum_artifacts > 0)
	{
		added_shares += traits.added_artifacts;

		i32 value = traits.added_artifacts * added_value / added_shares
		            + traits.initial_artifacts * initial_value / initial_shares;

		value = create_artifacts(value);

		i32 initial_part = value * initial_value / (initial_value + added_value);

		initial_value -= initial_part;
		added_value -= value - initial_part;
	}
	initial_shares = traits.initial_materials.get_sum();
	added_shares = traits.added_materials.get_sum();
	for (i32 i = k_material_count - 1; i >= 0; i--)
	{
		if (initial_value + added_value <= 0)
			break;

		i32 amount = 0;

		if (initial_shares > 0)
			amount += initial_value * traits.initial_materials[i] / initial_shares;
		if (added_shares > 0)
			amount += added_value * traits.added_materials[i] / added_shares;
		amount /= k_material_value[i];
		m_materials[i] = amount;

		i32 value = amount * k_material_value[i];
		i32 initial_part = value * initial_value / (initial_value + added_value);

		initial_value -= initial_part;
		added_value -= value - initial_part;
		initial_shares -= traits.initial_materials[i];
		added_shares -= traits.added_materials[i];
	}
	m_materials[k_gold] = m_materials[k_gold] / k_gold_unit * k_gold_unit;
}

bool t_creature_bank::write(std::streambuf& stream) const
{
	i32 i;

	put<t_creature_bank_type>(stream, m_type);
	t_creature_array::write(stream);
	put<u8>(stream, m_growth.size());
	for (i = 0; i < m_growth.size(); i++)
		::write(stream, &m_growth[i], sizeof(t_creature_pair));
	put<u32>(stream, m_value);
	put<u8>(stream, m_visited.size());
	if (m_visited.size() > 0)
		::write(stream, m_visited.begin(), m_visited.size());
	m_materials.write(stream);
	put<u8>(stream, m_artifacts.size());
	for (i = 0; i < m_artifacts.size(); i++)
		m_artifacts[i].write(stream);
	put<u8>(stream, m_empty_days);
	return true;
}

i32 t_creature_bank::get_version() const
{
	return k_version;
}

bool t_creature_bank::read(std::streambuf& stream, t_qualified_adv_object_type const& type, i32 version)
{
	i32 count;
	i32 i;

	m_type = get<t_creature_bank_type>(stream);
	if (version >= 1)
	{
		if (version < k_version_with_patrol)
		{
			if (!t_creature_array::read_version(stream, 0))
				return false;
		}
		else if (version < k_version_with_creature_array_version)
		{
			if (!t_creature_array::read_version(stream, 1))
				return false;
		}
		else if (!t_creature_array::read(stream))
			return false;
	}
	count = get<u8>(stream);
	m_growth.clear();
	for (i = 0; i < count; i++)
		m_growth.push_back(get<t_creature_pair>(stream));
	if (version >= 2)
	{
		m_value = get<u32>(stream);
		count = get<u8>(stream);
		m_visited.resize(count);
		if (count > 0)
			::read(stream, m_visited.begin(), m_visited.size());
	}
	else
		m_value = get_traits(m_type).value;
	m_materials.read(stream);
	count = get<u8>(stream);
	for (i = 0; i < count; i++)
	{
		m_artifacts.push_back(t_artifact());
		m_artifacts[i].read(stream);
	}
	m_empty_days = get<u8>(stream);
	return true;
}

// Retail bug: this is the reward of the start and not m_value, so the computer player does not see
// that a bank has grown.
//
// Retail bug: the guards get the owner of the army and not no owner. So the estimate takes them for
// the army of another player, not for a neutral one: the defender has the advantage, and the bonus
// of the computer players against neutral armies is left out. The combat itself counts it. The
// magic dampeners of the attacker's towns protect the guards here, too.
float t_creature_bank::ai_value(t_adventure_ai const& ai, t_creature_array const& army, i32 move_cost) const
{
	if (empty())
		return 0;
	else
	{
		t_owned_ptr<t_creature_array> defender = ai_copy_of_creature_array(*this);
		t_ai_army                     ai_army(army.get_map(), army.get_owner());

		ai_army.swap_creatures(*defender);

		float loss = value_lost_in_combat(&army, &ai_army, true);

		if (loss >= k_maximum_loss)
			return 0;

		float                value = army.ai_value() * -loss;
		t_bank_traits const& traits = get_traits(m_type);

		return value + traits.value;
	}
}

// Retail bug: the same wrong owner as in ai_value().
float t_creature_bank::ai_activation_value_drop(t_creature_array const& army) const
{
	if (empty())
		return 0;
	else
	{
		t_owned_ptr<t_creature_array> defender = ai_copy_of_creature_array(*this);
		t_ai_army                     ai_army(army.get_map(), army.get_owner());

		ai_army.swap_creatures(*defender);
		return value_lost_in_combat(&army, &ai_army, true);
	}
}

t_skill_mastery t_creature_bank::get_anti_stealth_level() const
{
	return t_creature_array::get_anti_stealth_level();
}

void t_creature_bank::update_state()
{
	if (m_map != NULL)
		m_map->record_update_event(this, false);
}
