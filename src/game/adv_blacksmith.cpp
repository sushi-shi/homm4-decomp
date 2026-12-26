#include "precompiled.h"

// FLAGGED FOR CLEANUP (accepted for 100%): nothing here needs this line. With it the adjustors and
// the type information stand in the order of the original.
class t_artifact;

#include "adv_blacksmith.h"

#include <map>
#include <vector>

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "ai_value.h"
#include "army.h"
#include "artifact_cost.h"
#include "artifact_properties.h"
#include "conservatory_spell_counts.h"
#include "default_artifacts.h"
#include "dialog_blacksmith.h"
#include "elements_of.h"
#include "enum_operators.h"
#include "external_string.h"
#include "hero_keyword_replacer.h"
#include "hero_portrait.h"
#include "installed_expansion.h"
#include "mouse_event.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "random.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "spell_properties.h"
#include "spell_set.h"
#include "streambuf_operators.h"

namespace
{
	int const k_version = 2;

	DATA_AT(0x00a8ef24)
	t_object_registration<t_adv_blacksmith> const k_registration(k_adv_object_blacksmith);
	DATA_AT(0x00a8ef20)
	t_object_registration<t_adv_conservatory> const k_conservatory_registration(k_adv_object_conservatory);
	DATA_AT(0x00a8ef1c)
	t_object_registration<t_adv_random_conservatory> const k_random_conservatory_registration(k_adv_object_random_conservatory);
}

// By the alignment.
//
// Evidence: the table lies in front of those of t_adv_blacksmith::create_items_list, so it
// stands before that function.
DATA_AT(0x00a4c7b8)
static char const* k_conservatory_model_names[] = {
	"mage_guilds.life", "mage_guilds.order", "mage_guilds.death", "mage_guilds.chaos", "mage_guilds.nature",
};

VA(0x00435760, 0x1da)
t_adv_blacksmith_base::t_adv_blacksmith_base(std::string const& model_name)
	: t_single_use_object(model_name)
{
}

VA(0x00435a50, 0x22a)
void t_adv_blacksmith_base::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                             t_adventure_frame* frame)
{
	t_counted_ptr<t_dialog_blacksmith> dialog;

	m_visited[army->get_owner_number()] = true;
	dialog = new t_dialog_blacksmith(frame);
	dialog->init_dialog(frame, army, m_potions, m_items, m_weapons, get_name());

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_marketplace)->play(get_sound_volume());
	dialog->run_modal();
	play_music(music);
	frame->update_funds();
}

VA(0x00435c80, 0x6)
int t_adv_blacksmith_base::get_version() const
{
	return k_version;
}

VA(0x00435c90, 0x434)
bool t_adv_blacksmith_base::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	int i;

	if (version < 1)
		return true;
	t_single_use_object::read(stream, type, version);
	for (i = 0; i < k_potion_count; i++)
	{
		if (version < 2)
			m_potions[i] = get_default_artifact(static_cast<t_artifact_type>(get<unsigned long>(stream)));
		else if (!m_potions[i].read(stream))
			return false;
	}
	for (i = 0; i < k_item_count; i++)
	{
		if (version < 2)
			m_items[i] = get_default_artifact(static_cast<t_artifact_type>(get<unsigned long>(stream)));
		else if (!m_items[i].read(stream))
			return false;
	}
	if (version < 2)
		m_weapons[0] = get_default_artifact(static_cast<t_artifact_type>(get<unsigned long>(stream)));
	else if (!m_weapons[0].read(stream))
		return false;
	return m_visited.read(stream);
}

VA(0x004360d0, 0x28)
void t_adv_blacksmith_base::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_single_use_object::place(map, point);
	if (m_potions[0].get_icon() == k_artifact_none)
		create_items_list();
}

VA(0x00436100, 0x73)
bool t_adv_blacksmith_base::write(std::streambuf& stream) const
{
	int i;

	t_single_use_object::write(stream);
	for (i = 0; i < k_potion_count; i++)
	{
		if (!m_potions[i].write(stream))
			return false;
	}
	for (i = 0; i < k_item_count; i++)
	{
		if (!m_items[i].write(stream))
			return false;
	}
	if (!m_weapons[0].write(stream))
		return false;
	return m_visited.write(stream);
}

VA(0x00436180, 0x4a6)
void t_adv_blacksmith_base::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	std::string             text;
	t_hero_keyword_replacer replacer;
	t_artifact              artifact; // Dead in retail (never used): the game constructs it
	int                     player_number = get_map()->get_local_player_number();
	int                     i;
	t_skill_mastery         information_level = get_information_level();

	if (information_level >= k_mastery_basic)
		m_visited[player_number] = true;
	if (!m_visited[player_number])
	{
		text = get_text("name");
		show_popup_text(text, event.screen_point);
		return;
	}
	for (i = 0; i < k_potion_count; i++)
		replacer.add_artifact(m_potions[i]);
	for (i = 0; i < k_item_count; i++)
		replacer.add_artifact(m_items[i]);
	for (i = 0; i < k_weapon_count; i++)
		replacer.add_artifact(m_weapons[i]);
	text = replacer(get_text("Help"));
	show_popup_text(text, event.screen_point);
}

void t_adv_blacksmith_base::visit(t_hero* hero)
{
}

// Dead in retail (never called): the numbers of the artifacts, ordered by what a hero of the
// army gets for the price.
//
// Evidence: in the debug build t_adv_blacksmith has the function, and keeps plain numbers of
// artifacts. With those this body has its size and all 15 calls at their places; that the price
// divides the value is our reading. In the game the destructor of t_artifact_value_query stands
// behind right_click, though nothing else in this file needs it, and on the Mac, too.
void t_adv_blacksmith_base::calculate_purchase_options(std::map<float, int>& options, t_creature_array const& army) const
{
	float value;
	int   index;
	int   i;
	int   j;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = army[i].get_const_hero();

		if (hero == 0)
			continue;
		for (j = 0; j < k_potion_count; j++)
		{
			t_artifact_value_query query(&army, hero, m_potions[j].get_icon());
			int                    cost = get_artifact_cost(m_potions[j]);

			if ((value = ai_value_of_artifact(query) / cost) > 0.0f)
				options.insert(std::map<float, int>::value_type(value, j));
		}
		for (j = 0; j < k_item_count; j++)
		{
			t_artifact_value_query query(&army, hero, m_items[j].get_icon());
			int                    cost = get_artifact_cost(m_items[j]);

			if ((value = ai_value_of_artifact(query) / cost) > 0.0f)
			{
				index = j + k_potion_count;
				options.insert(std::map<float, int>::value_type(value, index));
			}
		}
	}
}

VA(0x00436750, 0x9)
float t_adv_blacksmith_base::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	return 0;
}

VA(0x00436760, 0xcc)
t_adv_blacksmith::t_adv_blacksmith(std::string const& model_name)
	: t_adv_blacksmith_base(model_name)
{
}

VA(0x00437070, 0x15a)
static std::vector<t_artifact_type> get_potion_vector()
{
	std::vector<t_artifact_type> result;
	t_artifact_type              artifact;

	result.reserve(22);
	for (artifact = static_cast<t_artifact_type>(0); artifact < k_artifact_type_count; enum_incr(artifact))
	{
		if (!is_cut(artifact) && get_slot(artifact) == k_artifact_slot_potion)
			result.push_back(artifact);
	}
	return result;
}

// If the map allows fewer than five potions or three items, the rest are forbidden ones.
VA(0x00436940, 0x6f4)
void t_adv_blacksmith::create_items_list()
{
	DATA_AT(0x00a4c7cc)
	static t_artifact_type items[] = {
		k_artifact_axe,        k_artifact_chainmail, k_artifact_crossbow,  k_artifact_leather_armor,
		k_artifact_plate_mail, k_artifact_shield,    k_artifact_telescope,
	};
	DATA_AT(0x00a4c7e8)
	static t_artifact_type                    weapons[] = {
		k_artifact_greatsword,
		k_artifact_longbow,
		k_artifact_longsword,
		k_artifact_mages_staff,
	};
	static std::vector<t_artifact_type> const potion_vector = get_potion_vector();
	static std::vector<t_artifact_type> const item_vector(items, items + ELEMENTS_OF(items));
	static std::vector<t_artifact_type> const weapon_vector(weapons, weapons + ELEMENTS_OF(weapons));

	if (m_potions[0].get_icon() != k_artifact_none)
		return;

	std::vector<bool>     used;
	t_artifact_set const& allowed = m_map->get_allowed_artifacts();
	int                   count;
	int                   i;
	int                   choice;

	used.resize(potion_vector.size(), false);
	count = 0;
	for (i = 0; i < potion_vector.size(); i++)
	{
		if (allowed[potion_vector[i]])
			count++;
	}
	for (i = 0; i < k_potion_count; i++)
	{
		do
		{
			choice = random(0, potion_vector.size() - 1);
		} while (used[choice] || (allowed[potion_vector[choice]] == false && count > 0));
		m_potions[i] = get_default_artifact(potion_vector[choice]);
		used[choice] = true;
		count--;
	}
	used.assign(item_vector.size(), false);
	count = 0;
	for (i = 0; i < item_vector.size(); i++)
	{
		if (allowed[item_vector[i]])
			count++;
	}
	for (i = 0; i < k_item_count; i++)
	{
		do
		{
			choice = random(0, item_vector.size() - 1);
		} while (used[choice] || (allowed[item_vector[choice]] == false && count > 0));
		m_items[i] = get_default_artifact(item_vector[choice]);
		used[choice] = true;
		count--;
	}
	count = 0;
	for (i = 0; i < weapon_vector.size(); i++)
	{
		if (allowed[weapon_vector[i]])
			count++;
	}
	do
	{
		choice = random(0, weapon_vector.size() - 1);
		// Retail bug: this looks up the item of that number, not the weapon. So a weapon that the
		// map forbids can be on sale, and if all the items looked up are forbidden and a weapon is
		// not, the loop never ends.
	} while (allowed[item_vector[choice]] == false && count > 0);
	m_weapons[0] = get_default_artifact(weapon_vector[choice]);
}

VA(0x00437230, 0x1d4)
t_adv_conservatory::t_adv_conservatory(std::string const& model_name)
	: t_adv_blacksmith_base(model_name)
{
	if (get_installed_expansion() < 1)
	{
		ok_dialog(k_map_needs_addition);
		throw t_adventure_map::t_read_failure_no_message();
	}
	m_allowed_spells.set();
}

VA(0x00437560, 0x85)
bool t_adv_conservatory::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > 1)
		return false;
	switch (version)
	{
		case 1:
			if (!::read(stream, m_allowed_spells))
				return false;
			if (!::read(stream, m_required_spells))
				return false;
	}
	return true;
}

// The first item and the weapon come in front of the other items.
VA(0x004375f0, 0x23d)
void t_adv_conservatory::add_item(t_artifact*& item, t_spell spell)
{
	*item = get_parchment(spell);
	item++;
	if (item == m_potions + k_potion_count)
		item = m_items;
	else if (item == m_items + 1)
		item = m_weapons;
	else if (item == m_weapons + k_weapon_count)
		item = m_items + 1;
}

// FLAGGED FOR CLEANUP (accepted for 100%): this function is ours and nobody calls it. In the
// original something in front of the conservatory names `&=` of two sets of spells, and so it
// stands in front of set().
static inline void keep_allowed(std::bitset<k_spell_count>& spells, std::bitset<k_spell_count> const& allowed)
{
	spells &= allowed;
}

VA(0x00437830, 0x34f)
void t_adv_conservatory::create_items_list()
{
	std::bitset<k_spell_count> const& allowed_spells = get_map()->get_allowed_spells();
	std::bitset<k_spell_count>        spells[k_conservatory_level_count];
	t_town_type                       alignment = static_cast<t_town_type>(get_major_subtype());
	t_artifact*                       item;
	t_spell                           spell;
	int                               i;

	for (i = 0; i < k_conservatory_level_count; i++)
		spells[i].reset();
	for (spell = static_cast<t_spell>(0); spell < k_spell_count; enum_incr(spell))
	{
		if (get_spell_alignment(spell) != alignment)
			continue;
		if (!is_teachable(spell))
			continue;
		if (!m_allowed_spells[spell])
			continue;
		spells[get_spell_level(spell) - 1].set(spell);
	}
	item = m_potions;
	for (i = 0; i < k_conservatory_level_count; i++)
	{
		int                        count = 0;
		std::bitset<k_spell_count> choices = spells[i] & allowed_spells;

		if (k_conservatory_spell_counts[i] > choices.count())
			choices = spells[i];

		std::bitset<k_spell_count> required = spells[i] & m_required_spells;

		if (required.count() != 0)
		{
			for (spell = static_cast<t_spell>(0); spell < k_spell_count; enum_incr(spell))
			{
				if (required[spell])
				{
					count++;
					add_item(item, spell);
					choices[spell] = false;
				}
			}
		}

		int remaining = choices.count();

		while (count < k_conservatory_spell_counts[i])
		{
			// Retail bug: if the map allows fewer spells of a level than there are places,
			// remaining is 0 and random(0) divides by 0.
			int number = random(remaining);

			for (spell = static_cast<t_spell>(0); spell < k_spell_count; enum_incr(spell))
			{
				if (choices.test(spell))
				{
					if (number == 0)
						break;
					number--;
				}
			}
			count++;
			add_item(item, spell);
			choices.reset(spell);
			remaining--;
		}
	}
}

VA(0x00437b80, 0x244)
t_adv_random_conservatory::t_adv_random_conservatory(std::string const& model_name)
	: t_stationary_adventure_object(model_name), m_alignment(k_town_life), m_linkage_data(true)
{
	if (get_installed_expansion() < 2)
	{
		ok_dialog(k_map_needs_second_addition);
		throw t_adventure_map::t_read_failure_no_message();
	}
	m_allowed_spells.set();
}

VA(0x00437ea0, 0xa4)
bool t_adv_random_conservatory::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > 2)
		return false;
	switch (version)
	{
		default:
			m_linkage_data.reset();
			break;
		case 2:
			if (!::read(stream, m_allowed_spells))
				return false;
			if (!::read(stream, m_required_spells))
				return false;
			// fall through
		case 1:
			if (!m_linkage_data.read_from_map(stream))
				return false;
	}
	return true;
}

VA(0x00437f50, 0xe0)
bool t_adv_random_conservatory::preplacement(t_adventure_map& map, int pass)
{
	if (t_stationary_adventure_object::preplacement(map, pass))
		return true;
	switch (m_linkage_data.get_link_alignment(map, pass))
	{
		case t_linkage_data::k_link_life:
			m_alignment = k_town_life;
			break;
		case t_linkage_data::k_link_order:
			m_alignment = k_town_order;
			break;
		case t_linkage_data::k_link_death:
			m_alignment = k_town_death;
			break;
		case t_linkage_data::k_link_chaos:
			m_alignment = k_town_chaos;
			break;
		case t_linkage_data::k_link_nature:
			m_alignment = k_town_nature;
			break;
		case t_linkage_data::k_link_not_ready:
			return true;
		default:
			m_alignment = random(k_town_might);
			break;
	}
	return false;
}

VA(0x00438030, 0x173)
void t_adv_random_conservatory::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_adv_conservatory* conservatory = new t_adv_conservatory(k_conservatory_model_names[m_alignment]);

	conservatory->set_allowed_spells(m_allowed_spells);
	conservatory->set_required_spells(m_required_spells);
	conservatory->place(map, point);
}
