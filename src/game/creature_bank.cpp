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

	int const k_version_with_patrol = 3; // and with the place of the creatures
	int const k_version_with_creature_array_version = 4;
	int const k_version = k_version_with_creature_array_version;
	int const k_days_after_defeat = 28;
	int const k_maximum_start_days = 35;
	int const k_gold_unit = 250;

	DATA_AT(0x00984dd8)
	float const k_maximum_loss = 0.95f;
	DATA_AT(0x00984de0)
	double const k_value_of_experience = 3.0;

	// The artifacts of a reward in the order of their values.
	enum t_reward_artifact_type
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

	DATA_AT(0x00984de8)
	int const k_reward_artifact_value[k_reward_artifact_type_count] = {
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
	enum t_bank_creature_column
	{
		k_creature_column_initial,
		k_creature_column_per_day,
		k_creature_column_keyword
	};

	struct t_bank_traits
	{
		std::vector<t_creature_type> creatures;
		std::vector<int>             initial_counts;
		std::vector<int>             growth; // in a day; k_creature_unit is one creature
		// The shares of the materials and of the artifacts in the reward that the bank begins with
		// and in what is added to it.
		t_material_array initial_materials;
		t_material_array added_materials;
		int              initial_artifacts;
		int              added_artifacts;
		int              value; // of the initial reward
		int              maximum[k_reward_artifact_type_count];
		int              maximum_artifacts; // of all kinds together
	}; // SIZE(t_bank_traits, 0xb4)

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

	VA(0x006480c0, 0x464)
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
			int                  i;

			if (type < 0)
				continue;

			t_bank_traits& traits = m_traits[type];

			for (i = 0; i < k_creature_kinds; i++)
			{
				creature = get_creature(cells[k_column_creatures + i * k_columns_of_creature + k_creature_column_keyword]);

				if (creature == k_creature_none)
					continue;
				traits.creatures.push_back(creature);

				int number = atoi(cells[k_column_creatures + i * k_columns_of_creature + k_creature_column_initial].c_str());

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

			int parchments = atoi(cells[k_column_parchments].c_str());
			int scrolls = atoi(cells[k_column_scrolls].c_str());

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

			int value = 0;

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
	DATA_AT(0x00aafcd8)
	static t_bank_traits_table table;

	return table[type];
}

VA(0x006485d0, 0x236)
t_creature_bank::t_creature_bank(t_stationary_adventure_object const& other)
	: t_stationary_adventure_object(other)
{
	m_type = static_cast<t_creature_bank_type>(get_major_subtype());
	m_empty_days = 0;
	m_value = 0;

	t_bank_traits const& traits = get_traits(m_type);
	t_creature_pair      pair;
	int                  i;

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
VA(0x00648980, 0x8ba)
void t_creature_bank::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                       t_adventure_frame* frame)
{
	int player_number = army->get_owner_number();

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
VA(0x00649240, 0x4ca)
void t_creature_bank::on_combat_end(t_army* army, t_combat_result result, t_creature_array* losses, t_adventure_frame* frame)
{
	frame->update_army(army);
	if (attacker_lost(result))
		return;

	t_player* player = army->get_owner();

	player->gain(m_materials);
	for (int i = 0; i < m_artifacts.size(); i++)
		army->add(m_artifacts[i]);
	if (!player->is_computer())
	{
		t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(NULL);
		t_hero_keyword_replacer       replacer;
		std::string                   text;
		int                           i;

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
	m_empty_days = k_days_after_defeat;
}

VA(0x00649710, 0x12c)
void t_creature_bank::initialize(t_adventure_map& map)
{
	t_stationary_adventure_object::initialize(map);
	reset();
	add_value(random(0, k_maximum_start_days), map);
	t_creature_array::initialize();
	map.cache_adventure_object_state(this);
}

bool t_creature_bank::preplacement(t_adventure_map& map, int pass)
{
	return false;
}

VA(0x00649840, 0x10)
void t_creature_bank::read_postplacement(t_adventure_map& map)
{
	t_stationary_adventure_object::read_postplacement(map);
	t_creature_array::read_postplacement(map);
}

void t_creature_bank::reset()
{
	t_bank_traits const& traits = get_traits(m_type);
	int                  i;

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

VA(0x00649850, 0x26)
void t_creature_bank::on_event_record_start()
{
	t_stationary_adventure_object::on_event_record_start();
	if (m_map != NULL && m_map->get_saved_game_version() >= 0
	    && m_map->get_saved_game_version() < k_saved_game_version_with_object_states)
		m_map->cache_adventure_object_state(this);
}

VA(0x00649880, 0x33)
void t_creature_bank::process_new_day()
{
	if (m_empty_days > 0)
		m_empty_days--;
	else
		add_value(1, *get_map());
}

VA(0x006498c0, 0x53e)
void t_creature_bank::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	bool            is_visited = false;
	int             player_number = get_map()->get_local_player_number();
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

VA(0x00649e00, 0x118)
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

VA(0x00649f20, 0x219)
int t_creature_bank::create_artifacts(int value)
{
	t_bank_traits const& traits = get_traits(m_type);
	int                  counts[k_reward_artifact_type_count];
	int                  rest = value;
	int                  count;
	int                  i;
	bool                 changed;

	for (i = 0; i < k_reward_artifact_type_count; i++)
		counts[i] = 0;
	// As many of each kind as the value allows, the dear ones first.
	do
	{
		int all_values = 0;

		count = 0;

		int used_value = 0;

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
				int added = rest / all_values;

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

	int cheapest = -1;

	// Then the cheapest ones are given for dearer ones.
	int maximum_count = traits.maximum_artifacts;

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

			int removed = count - maximum_count;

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
			// Chosen, not proven: the continue here. One in the first loop over the kinds
			// instead fits all five releases and the debug build, too. The debug build rules
			// out `||`, two nested ifs and a continue in both loops or in neither.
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
VA(0x0064a140, 0xcf0)
void t_creature_bank::create_artifacts(int* counts)
{
	t_bank_traits const& traits = get_traits(m_type);
	bool                 has_potions = traits.maximum[k_reward_potion] > 0;
	int                  current[k_reward_artifact_type_count];
	int                  i;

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

VA(0x0064ae30, 0x145)
void t_creature_bank::add_value(int days, t_adventure_map& map)
{
	t_bank_traits const& traits = get_traits(m_type);
	bool                 changed = false;
	int                  i;

	for (i = 0; i < m_growth.size(); i++)
	{
		m_growth[i].amount += traits.growth[i] * days * get_monster_difficulty(map.get_player_difficulty());
		if (m_growth[i].amount >= k_creature_unit)
		{
			int count = m_growth[i].amount >> 8;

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
VA(0x0064af80, 0x1ea)
void t_creature_bank::set_reward()
{
	int                  initial_shares = 0;
	int                  added_shares = 0;
	t_bank_traits const& traits = get_traits(m_type);
	int                  initial_value = traits.value;
	int                  added_value = m_value - initial_value;

	initial_shares = traits.initial_artifacts + traits.initial_materials.get_sum();
	added_shares = traits.added_materials.get_sum();
	if (traits.maximum_artifacts > 0)
	{
		added_shares += traits.added_artifacts;

		int value = traits.added_artifacts * added_value / added_shares
		            + traits.initial_artifacts * initial_value / initial_shares;

		value = create_artifacts(value);

		int initial_part = value * initial_value / (initial_value + added_value);

		initial_value -= initial_part;
		added_value -= value - initial_part;
	}
	initial_shares = traits.initial_materials.get_sum();
	added_shares = traits.added_materials.get_sum();
	for (int i = k_material_count - 1; i >= 0; i--)
	{
		if (initial_value + added_value <= 0)
			break;

		int amount = 0;

		if (initial_shares > 0)
			amount += initial_value * traits.initial_materials[i] / initial_shares;
		if (added_shares > 0)
			amount += added_value * traits.added_materials[i] / added_shares;
		amount /= k_material_value[i];
		m_materials[i] = amount;

		int value = amount * k_material_value[i];
		int initial_part = value * initial_value / (initial_value + added_value);

		initial_value -= initial_part;
		added_value -= value - initial_part;
		initial_shares -= traits.initial_materials[i];
		added_shares -= traits.added_materials[i];
	}
	m_materials[k_gold] = m_materials[k_gold] / k_gold_unit * k_gold_unit;
}

VA(0x0064b170, 0x253)
bool t_creature_bank::write(std::streambuf& stream) const
{
	int i;

	put<t_creature_bank_type>(stream, m_type);
	t_creature_array::write(stream);
	put<unsigned char>(stream, m_growth.size());
	for (i = 0; i < m_growth.size(); i++)
		::write(stream, &m_growth[i], sizeof(t_creature_pair));
	put<unsigned long>(stream, m_value);
	put<unsigned char>(stream, m_visited.size());
	if (m_visited.size() > 0)
		::write(stream, m_visited.begin(), m_visited.size());
	m_materials.write(stream);
	put<unsigned char>(stream, m_artifacts.size());
	for (i = 0; i < m_artifacts.size(); i++)
		m_artifacts[i].write(stream);
	put<unsigned char>(stream, m_empty_days);
	return true;
}

int t_creature_bank::get_version() const
{
	return k_version;
}

VA(0x0064b3d0, 0x410)
bool t_creature_bank::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	int count;
	int i;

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
	count = get<unsigned char>(stream);
	m_growth.clear();
	for (i = 0; i < count; i++)
		m_growth.push_back(get<t_creature_pair>(stream));
	if (version >= 2)
	{
		m_value = get<unsigned long>(stream);
		count = get<unsigned char>(stream);
		m_visited.resize(count);
		if (count > 0)
			::read(stream, m_visited.begin(), m_visited.size());
	}
	else
		m_value = get_traits(m_type).value;
	m_materials.read(stream);
	count = get<unsigned char>(stream);
	for (i = 0; i < count; i++)
	{
		m_artifacts.push_back(t_artifact());
		m_artifacts[i].read(stream);
	}
	m_empty_days = get<unsigned char>(stream);
	return true;
}

// Retail bug: this is the reward of the start and not m_value, so the computer player does not see
// that a bank has grown.
//
// Retail bug: the guards get the owner of the army and not no owner. So the estimate takes them for
// the army of another player, not for a neutral one: the defender has the advantage, and the bonus
// of the computer players against neutral armies is left out. The combat itself counts it. The
// magic dampeners of the attacker's towns protect the guards here, too.
VA(0x0064b7e0, 0x1c1)
float t_creature_bank::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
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
VA(0x0064b9b0, 0x10a)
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

VA(0x0064bac0, 0x8)
t_skill_mastery t_creature_bank::get_anti_stealth_level() const
{
	return t_creature_array::get_anti_stealth_level();
}

VA(0x0064bad0, 0x12)
void t_creature_bank::update_state()
{
	if (m_map != NULL)
		m_map->record_update_event(this, false);
}
