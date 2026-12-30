#include "precompiled.h"

#include "army.h"

#include <assert.h>
#include <algorithm>

#include "abstract_script_action.h"
#include "adv_actor_model.h"
#include "adv_actor_model_cache.h"
#include "adv_object_icon_type.h"
#include "adventure_ai.h"
#include "ai_army_data_cache.h"
#include "ai_value.h"
#include "alignment_relationship.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "angle.h"
#include "army_info_window.h"
#include "combat_context_army.h"
#include "combat_result.h"
#include "creature.h"
#include "creature_traits.h"
#include "dialog_charm.h"
#include "dialog_enemy_runs.h"
#include "dialog_full_army.h"
#include "elements_of.h"
#include "enemy_charm_result.h"
#include "enum_operators.h"
#include "external_string.h"
#include "float_object.h"
#include "footprint.h"
#include "hero.h"
#include "main_window.h"
#include "map_version.h"
#include "options.h"
#include "path_search_type.h"
#include "patrol_radius.h"
#include "player.h"
#include "random.h"
#include "respawn_point.h"
#include "run_combat.h"
#include "script_context.h"
#include "script_targeting.h"
#include "simple_dialog.h"
#include "streambuf_operators.h"
#include "string_insensitive_compare.h"

// Evidence: the debug build has it among the public names.
DATA_AT(0x00a99b60)
extern t_external_string const k_text_empty_ship_name("empty_ship_name.misc");

static int const k_map_version = k_army_map_version_with_start_creatures;

// The versions of an army in a saved game, by what came with them.
static int const k_version_with_boat = 2;
static int const k_version_with_bridges = 3;
static int const k_version_with_events = 4;
static int const k_version_with_initial_strength = 5; // and with the place and the patrol of its creatures
static int const k_version_with_ai_wander_direction = 6;
static int const k_version_with_ai_importance = 8;
static int const k_version_with_creature_array_version = 9;
static int const k_version = k_version_with_creature_array_version;

namespace
{
	template <class t_event>
	bool read_events(std::streambuf& stream, int version, int script_version, std::vector<t_counted_ptr<t_event> >& events);
	template <class t_event>
	bool read_events_from_map(std::streambuf& stream, int version, std::vector<t_counted_ptr<t_event> >& events);
	template <class t_event>
	bool write_events(std::streambuf& stream, std::vector<t_counted_ptr<t_event> > const& events);
}

VA(0x0051fa90, 0x1d5)
t_army::t_army()
{
	init();
}

VA(0x0051fcc0, 0x1da)
t_army::t_army(t_creature_array* creatures)
	: t_creature_array(creatures)
{
	init();
}

VA(0x0051fea0, 0x208)
t_army::t_army(t_army* other)
	: t_creature_array(other)
{
	init();
	m_owner_number = other->get_owner_number();
	m_boat_type = other->get_boat_type();
}

VA(0x005200b0, 0x1df)
t_army::t_army(t_town_type boat_type)
{
	init();
	m_boat_type = boat_type;
}

VA(0x00520290, 0x25e)
t_army::t_army(t_creature_type creature, int count, int creature_experience, int growth, int hero_experience,
               t_patrol_type patrol_type, unsigned char patrol_radius, t_adv_map_point location)
{
	init();
	m_initial_alignment = get_traits(creature).alignment;
	m_initial_creature_experience = creature_experience;
	m_initial_growth = growth;
	m_initial_hero_experience = hero_experience;
	m_patrol_type = patrol_type;
	m_patrol_radius = patrol_radius;
	m_initial_location = location;
	// Pirates come on a ship.
	if (creature == k_creature_pirate)
		m_boat_type = k_town_chaos;
	add(creature, count);
}

VA(0x005204f0, 0x253)
void t_army::init()
{
	m_model = get_adv_actor_model_cache("hero.chaos_magic_female").get();
	assert(m_model.get() != NULL);
	set_action(k_adv_actor_action_wait);
	m_in_combat = false;
	m_initial_alignment = k_town_none;
	m_initial_creature_experience = -1;
	m_initial_growth = -1;
	m_initial_hero_experience = -1;
	m_destination.row = -1;
	m_destination.column = -1;
	m_destination.level = -1;
	m_destination.on_bridge = false;
	m_partial_movement = 0;
	m_owner_number = k_no_player_number;
	m_is_graveyard = false;
	m_boat_type = k_town_none;
	m_initial_color = k_player_gray;
	m_is_in_owner_army_list = false;
	m_is_in_owner_graveyard_list = false;
	m_is_in_owner_object_list = false;
	m_scouting_range = 0;
	m_ai_wander_direction = k_no_wander_direction;
	m_ai_importance = k_ai_importance_normal;
	m_sleeping = false;
	m_add_start_creatures = false;
	std::fill(m_built_in_events, m_built_in_events + k_army_scriptable_event_count,
	          t_counted_ptr<t_ownable_built_in_event>(new t_ownable_built_in_event));
}

VA(0x00520750, 0x270)
t_army::~t_army()
{
}

VA(0x005209c0, 0x48)
void t_army::add_to_owner_army_list()
{
	assert(!m_is_graveyard);

	t_player* owner = get_owner();

	if (owner == NULL)
		return;
	if (!m_is_in_owner_army_list && !empty())
	{
		m_is_in_owner_army_list = true;
		owner->add_army(this);
	}
}

VA(0x00520a10, 0x48)
void t_army::add_to_owner_graveyard_list()
{
	assert(m_is_graveyard);

	t_player* owner = get_owner();

	if (owner == NULL)
		return;
	if (!m_is_in_owner_graveyard_list && !empty())
	{
		m_is_in_owner_graveyard_list = true;
		owner->add_graveyard(this);
	}
}

void t_army::add_to_owner_object_list()
{
	t_player* owner = get_owner();

	if (owner == NULL)
		return;
	if (!m_is_in_owner_object_list)
	{
		m_is_in_owner_object_list = true;
		owner->add_object(this);
	}
}

VA(0x00520a60, 0x32)
void t_army::remove_from_owner_army_list()
{
	if (m_is_in_owner_army_list)
	{
		m_is_in_owner_army_list = false;

		t_player* owner = get_owner();

		if (owner != NULL)
			owner->remove_army(this);
	}
}

VA(0x00520aa0, 0x32)
void t_army::remove_from_owner_graveyard_list()
{
	if (m_is_in_owner_graveyard_list)
	{
		m_is_in_owner_graveyard_list = false;

		t_player* owner = get_owner();

		if (owner != NULL)
			owner->remove_graveyard(this);
	}
}

VA(0x00520ae0, 0x45)
void t_army::remove_from_owner_object_list()
{
	if (m_is_in_owner_object_list)
	{
		m_is_in_owner_object_list = false;

		t_player* owner = get_owner();

		if (owner != NULL)
			owner->remove_object(this);
	}
}

void t_army::add_to_owner_lists()
{
	add_to_owner_object_list();
	if (m_is_graveyard)
		add_to_owner_graveyard_list();
	else
		add_to_owner_army_list();
}

void t_army::remove_from_owner_lists()
{
	remove_from_owner_graveyard_list();
	remove_from_owner_army_list();
	remove_from_owner_object_list();
}

// Evidence: the debug build has the same shape up to add_to_owner_army_list(). Behind it, it
// returns where Complete reports `changed`, and makes the model from the creature or the hero
// itself. update_model of t_town at 0x0089ae70 has the same end, and shows that `changed` goes to
// record_update_event without a helper.
VA(0x00520b30, 0x5c0)
void t_army::update_state()
{
	t_actor::update_state();
	m_is_graveyard = true;

	bool is_empty = true;
	int  i;

	for (i = 0; i < k_size; i++)
	{
		if ((*this)[i].get_number() > 0)
		{
			is_empty = false;
			if (!(*this)[i].is_dead())
			{
				m_is_graveyard = false;
				break;
			}
		}
	}

	t_cached_ptr<t_adv_actor_model> model;
	bool                            highlight = false;

	if (is_empty)
	{
		m_is_graveyard = false;
		if (is_boat())
		{
			remove_from_owner_graveyard_list();
			remove_from_owner_army_list();

			std::string name("ships.");

			name += k_town_keyword[m_boat_type];
			model = get_adv_actor_model_cache(name).get();
		}
		else
		{
			remove_from_owner_lists();
			return;
		}
	}
	else
	{
		t_creature_stack& leader = get_leader();

		if (m_is_graveyard)
		{
			remove_from_owner_army_list();
			add_to_owner_graveyard_list();
			m_boat_type = k_town_none;

			std::string name("tombstones.");

			name += k_town_keyword[leader.get_alignment()];
			model = get_adv_actor_model_cache(name).get();
		}
		else
		{
			remove_from_owner_graveyard_list();
			add_to_owner_army_list();
			if (is_boat())
			{
				std::string name("ships.");

				name += k_town_keyword[m_boat_type];
				model = get_adv_actor_model_cache(name).get();
			}
			else
				model = leader.get_adv_model();
			highlight = get_owner_number() < 0;
		}
	}
	update_scouting_range();

	bool changed;

	if (model.get() == m_model.get() && highlight == is_highlighted())
		changed = false;
	else
	{
		t_float_object float_object(this);

		if (model.get() != m_model.get())
		{
			m_model = model;
			on_model_changed();
		}
		enable_highlight(highlight);
		changed = true;
	}
	if (m_map != NULL)
		m_map->record_update_event(this, changed);
}

VA(0x005210f0, 0x16)
void t_army::process_new_day()
{
	t_creature_array::process_new_day(true);
	t_actor::process_new_day();
}

VA(0x00521110, 0x7)
t_army* t_army::get_army()
{
	return this;
}

t_army const* t_army::get_army() const
{
	return this;
}

VA(0x00521120, 0x7)
t_adv_actor_model const& t_army::get_model() const
{
	return *m_model;
}

VA(0x00521130, 0xff)
void t_army::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	t_counted_ptr<t_army> self = this;

	run_army_info_window(this, frame);
	if (frame != NULL)
	{
		t_adventure_map* map = frame->get_map();

		if (map != NULL && get_map() != NULL && get_owner_number() == map->get_local_player_number() && is_on_map() && !empty()
		    && !is_graveyard())
			frame->select_army(this);
	}
}

VA(0x00521230, 0x92)
std::string t_army::get_name() const
{
	if (empty() && is_boat())
		return k_text_empty_ship_name;

	t_creature_stack const& leader = get_leader();

	return leader.get_army_name();
}

VA(0x005212d0, 0x8b)
void t_army::set_path(t_adventure_path const& path)
{
	m_path = path;
	m_partial_movement = 0;
	if (path.empty())
	{
		m_destination.row = -1;
		m_destination.column = -1;
	}
	else
		m_destination = path.front();
}

VA(0x00521360, 0xd7)
t_bitmap_cursor const& t_army::get_cursor(t_adventure_map_window const& window, t_army const* army) const
{
	if (army == NULL)
		return window.get_normal_cursor();
	if (same_team(army->get_owner(), get_owner()))
		return window.get_transfer_cursor();
	if (empty() && m_boat_type != k_town_none)
		return window.get_activate_cursor();
	if (m_is_graveyard)
		return window.get_move_cursor();
	return window.get_attack_cursor();
}

VA(0x00521440, 0x8f)
void t_army::move(t_level_map_point_2d const& point)
{
	t_adv_map_point         new_position(point, m_position.on_bridge);
	t_adventure_tile const& tile = m_map->get_adv_tile(point);

	new_position.on_bridge = tile.has_ramp() || (m_position.on_bridge && tile.has_bridge());
	t_actor::move(new_position);
}

VA(0x005214d0, 0x235)
void t_army::leave_boat(t_level_map_point_2d const& point)
{
	t_adv_map_point       old_position = get_position();
	t_counted_ptr<t_army> boat;

	boat = new t_army(m_boat_type);
	boat->set_owner(get_owner_number());
	boat->place(*m_map, old_position);
	m_boat_type = k_town_none;
	move(point);
	m_destination.row = -1;
	m_destination.column = -1;
	expend_embarkation_movement();
	update_state();

	t_adventure_frame* frame = get_adventure_frame();

	frame->update();
	frame->refresh_path();
	frame->reset_pathfinder();
	update_frame();
	if (m_map != NULL)
		m_map->record_teleport_event(this, old_position, point);
}

VA(0x00521710, 0x9)
bool t_army::is_graveyard() const
{
	return m_is_graveyard;
}

// Moves the creatures of the second army that have a place in the first one.
VA(0x00521720, 0x5a)
void merge(t_creature_array& destination, t_creature_array& source)
{
	int i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (source[i].get_number() == 0)
			continue;
		if (destination.add(source[i].get_creature_type(), source[i].get_number()))
			source.clear(i);
	}
}

// Takes the losses out of the army.
VA(0x00522470, 0xaa)
static void remove(t_creature_array& army, t_creature_array const& losses)
{
	int i;
	int j;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		int count = losses[i].get_number();

		if (count == 0)
			continue;

		t_creature_type type = losses[i].get_creature_type();

		for (j = 0; j < t_creature_array::k_size; j++)
		{
			if (army[j].get_creature_type() == type)
			{
				if (count <= army[j].get_number())
				{
					army.remove(count, j);
					break;
				}
				count -= army[j].get_number();
				army.clear(j);
			}
		}
	}
}

namespace
{
	// How many experience points of creatures a hero of the first level charms or, for gold, wins
	// over; the first place is for no skill.
	DATA_AT(0x0097aa68)
	int const k_charm_experience[k_skill_mastery_count + 1] = {60, 60, 120, 180, 240, 300};
	DATA_AT(0x0097aa80)
	int const k_diplomacy_experience[k_skill_mastery_count + 1] = {120, 120, 240, 360, 480, 600};
}

inline int get_skill_power(t_hero const* hero, t_skill_type skill)
{
	if (hero == NULL)
		return 0;
	return hero->get_skill_power(skill);
}

inline t_skill_mastery get_charm_skill_level(t_hero const* hero, t_skill_type skill)
{
	if (hero == NULL)
		return k_mastery_basic;
	if (hero->get_skill(skill) < k_mastery_basic)
		return k_mastery_basic;
	return hero->get_skill(skill);
}

// The creatures that the hero wins over through Charm. The power is what the hero has more than the
// other side, in percent.
static void get_charmed_creatures(t_creature_array& result, t_creature_array const& creatures, int power, t_hero const& hero)
{
	assert(power > 0);
	assert(power <= 100);

	int mastery = hero.get_skill(k_skill_charm) + 1;
	int experience = k_charm_experience[mastery];
	int i;
	// Chosen for the match, not proven: the debug build has 8 bytes in its frame here that nothing
	// reads; the names are ours.
	int size;
	int total;

	experience += experience * (hero.get_level() - 1) / 10;
	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature const* creature = creatures[i].get_creature();

		if (creature == NULL)
			continue;
		if (creature->has_ability(k_ability_undead) || creature->has_ability(k_ability_mechanical))
			continue;
		if (creature->get_creature_type() == k_creature_mermaid || creature->get_creature_type() == k_creature_sea_monster)
			continue;

		int count = creature->get_number() * power / 100;

		if (count == 0)
			continue;

		int experience_value = creature->get_experience_value(1);
		int max_count = experience / experience_value;

		if (max_count < count)
			count = max_count;
		if (count == 0)
			continue;
		experience -= count * experience_value;
		result.add(creature->get_creature_type(), count);
	}
}

// The same through Diplomacy: creatures come only if no creature of the army is of a town that is
// opposed to theirs.
static void get_diplomacy_creatures(t_creature_array& result, t_creature_array const& creatures, t_creature_array const& army,
                                    int power, t_hero const& hero)
{
	// Chosen for the match, not proven: the debug build copies a parameter of four bytes here;
	// which one, and the name, is ours.
	t_hero const* leader = &hero;

	assert(power > 0);
	assert(power <= 100);

	int  mastery = leader->get_skill(k_skill_diplomacy) + 1;
	int  experience = k_diplomacy_experience[mastery];
	bool is_possible[k_town_type_count];
	int  i;

	experience += experience * (leader->get_level() - 1) / 10;
	for (i = 0; i < k_town_type_count; i++)
		is_possible[i] = true;
	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (army[i].get_number() == 0)
			continue;

		t_town_type alignment = army[i].get_alignment();
		t_town_type town;

		for (town = k_town_life; town < k_town_type_count; enum_incr(town))
		{
			if (get_alignment_relationship(alignment, town) == k_alignment_opposed)
				is_possible[town] = false;
		}
	}
	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature const* creature = creatures[i].get_creature();

		if (creature == NULL)
			continue;
		if (!is_possible[creature->get_alignment()])
			continue;
		if (creature->get_creature_type() == k_creature_mermaid || creature->get_creature_type() == k_creature_sea_monster)
			continue;

		int count = creature->get_number() * power / 100;

		if (count == 0)
			continue;

		int experience_value = creature->get_experience_value(1);
		int max_count = experience / experience_value;

		if (max_count < count)
			count = max_count;
		if (count == 0)
			continue;
		experience -= count * experience_value;
		result.add(creature->get_creature_type(), count);
	}
}

// The heroes of an army that is three times as strong win creatures of this one over. What they
// charm comes for nothing; what comes through Diplomacy costs half of its price. The player gets
// one of the two, and the computer takes what is worth more.
VA(0x00521780, 0xcec)
void t_army::do_charm(t_army* army, t_adventure_frame* frame)
{
	t_player* player = army->get_owner();

	if (player == NULL)
		return;

	t_creature_array& army_creatures = army->get_creatures();
	int               experience = army_creatures.get_experience_value();
	int               own_experience = get_experience_value();

	if (experience < own_experience * 3)
		return;

	t_creature_array creatures;
	t_ai_army        charmed_creatures(army->get_map(), get_owner());
	t_ai_army        diplomacy_creatures(army->get_map(), get_owner());
	int              i;

	for (i = 0; i < k_size; i++)
	{
		if ((*this)[i].get_number() != 0 && (*this)[i].get_creature() != NULL)
			creatures.add((*this)[i].get_creature_type(), (*this)[i].get_number());
	}

	t_hero* charm_hero = army_creatures.get_most_powerful_skill(k_skill_charm);
	int     charm_power = ::get_skill_power(charm_hero, k_skill_charm);
	t_hero* diplomacy_hero = army_creatures.get_most_powerful_skill(k_skill_diplomacy);
	int     diplomacy_power = ::get_skill_power(diplomacy_hero, k_skill_diplomacy);
	int     charm_resistance = get_most_powerful_skill_power(k_skill_charm);
	int     diplomacy_resistance = get_most_powerful_skill_power(k_skill_diplomacy);

	charm_resistance *= 2;
	if (diplomacy_resistance < charm_resistance)
		diplomacy_resistance = charm_resistance;
	charm_resistance = diplomacy_resistance / 2;
	if (charm_power > charm_resistance)
		get_charmed_creatures(charmed_creatures, creatures, charm_power - charm_resistance, *charm_hero);
	if (diplomacy_power > diplomacy_resistance)
		get_diplomacy_creatures(diplomacy_creatures, creatures, *army, diplomacy_power - diplomacy_resistance,
		                        *diplomacy_hero);
	if (charmed_creatures.empty() && diplomacy_creatures.empty())
		return;
	if (player->is_computer())
	{
		float             diplomacy_value = 0.0f;
		float             charm_value = 0.0f;
		int               cost = 0;
		t_ai_army_builder diplomacy_builder(*army->get_ai(), army->get_creatures(), diplomacy_creatures, false);
		t_ai_army_builder charm_builder(*army->get_ai(), army->get_creatures(), charmed_creatures, false);

		if (!diplomacy_creatures.empty())
		{
			for (i = 0; i < k_size; i++)
			{
				if (diplomacy_creatures[i].get_number() == 0)
					continue;
				cost += diplomacy_creatures[i].get_creature()->get_traits().cost[k_gold]
					* diplomacy_creatures[i].get_number();
			}
			cost >>= 1;
			if (player->ai_get_discretionary_amount(k_gold) > cost)
			{
				float experience_value = ai_value_of_xp(army, diplomacy_creatures.get_experience_value());
				float gain = diplomacy_builder.shuffle_armies();
				float price = player->get_material_value(k_gold) * cost;

				diplomacy_value = gain - price - experience_value;
			}
		}
		if (!charmed_creatures.empty())
		{
			float experience_value = ai_value_of_xp(army, charmed_creatures.get_experience_value());
			float gain = charm_builder.shuffle_armies();

			charm_value = gain - experience_value;
		}
		if (charm_value <= 0.0 && diplomacy_value <= 0.0)
			return;
		if (diplomacy_value > charm_value)
		{
			show_enemy_charm_result(get_owner(), false, diplomacy_hero, diplomacy_creatures, get_adventure_frame());
			::remove(*this, diplomacy_creatures);

			t_material_array materials;

			materials[k_gold] = cost;
			player->ai_spend_discretionary(materials);
			diplomacy_builder.build_armies(army->get_creatures(), diplomacy_creatures);
			if (!diplomacy_creatures.empty())
				create_army(*army, diplomacy_creatures);
		}
		else
		{
			show_enemy_charm_result(get_owner(), true, charm_hero, charmed_creatures, get_adventure_frame());
			::remove(*this, charmed_creatures);
			charm_builder.build_armies(army->get_creatures(), charmed_creatures);
			if (!charmed_creatures.empty())
				create_army(*army, charmed_creatures);
		}
		return;
	}

	t_counted_ptr<t_dialog_charm> dialog;
	t_skill_mastery               charm_mastery = get_charm_skill_level(charm_hero, k_skill_charm);
	t_skill_mastery               diplomacy_mastery = get_charm_skill_level(diplomacy_hero, k_skill_diplomacy);

	dialog = new t_dialog_charm(diplomacy_creatures, charmed_creatures, diplomacy_mastery, charm_mastery,
	                            player->get_funds()[k_gold], frame);

	int result = dialog->run_modal();

	switch (result)
	{
	case t_dialog_charm::k_result_close:
		return;
	case t_dialog_charm::k_result_ok:
		if (get_owner() != NULL && !get_owner()->is_local())
			show_enemy_charm_result(get_owner(), true, charm_hero, charmed_creatures, get_adventure_frame());
		::remove(*this, charmed_creatures);
		merge(army_creatures, charmed_creatures);
		break;
	case t_dialog_charm::k_result_buy:
		if (get_owner() != NULL && !get_owner()->is_local())
			show_enemy_charm_result(get_owner(), false, diplomacy_hero, diplomacy_creatures, get_adventure_frame());
		player->spend(k_gold, dialog->get_diplomacy_cost());
		::remove(*this, diplomacy_creatures);
		merge(army_creatures, diplomacy_creatures);
		charmed_creatures.clear();
		merge(charmed_creatures, diplomacy_creatures);
		break;
	}
	if (!charmed_creatures.empty())
		run_full_army_dialog(player, frame, army_creatures, charmed_creatures);
}

VA(0x00522520, 0x40)
void t_army::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame)
{
	touch_armies(army, point, direction, frame, get_position());
}

// The army has walked into this one: it boards the empty ship, fights the enemy, or
// the two exchange creatures.
VA(0x00522560, 0x8aa)
void t_army::touch_armies(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame,
                          t_adv_map_point const& origin)
{
	if (empty() && is_boat())
	{
		// An army on a ship takes the empty one over, and the two exchange creatures below.
		if (army->is_boat())
		{
			set_owner(army->get_owner_number());
			update_state();
		}
		else
		{
			t_level_map_point_2d position = get_position();
			t_town_type          boat_type = m_boat_type;
			t_adv_map_point      old_position = army->get_position();

			if (m_map != NULL)
				m_map->record_teleport_event(army, old_position, position);
			destroy();
			army->move(position);
			army->m_boat_type = boat_type;
			army->expend_embarkation_movement();
			army->update_state();
			frame->reset_pathfinder();
			frame->refresh_path();

			t_adventure_frame* army_frame = army->get_adventure_frame();

			if (army_frame->get_selected_army() == army)
			{
				army_frame->update_armies();
				army_frame->update_army();
			}
			army->trigger_events();
			return;
		}
	}
	if (!same_team(army->get_owner(), get_owner()))
	{
		if (m_is_graveyard)
			return;
		execute_script(k_army_event_begin_combat, army);
		if (get_map()->is_game_over())
			return;
		army->execute_script(k_army_event_begin_combat, this);
		if (get_map()->is_game_over())
			return;
		if (army->has_action(k_adv_actor_action_attack))
			army->set_action(k_adv_actor_action_attack);
		army->set_in_combat(true);

		int angle = get_angle(get_position(), army->get_position());

		set_direction(::get_direction(angle));
		set_in_combat(true);
		paint_windows();

		bool gives_up = false;

		do_charm(army, frame);
		frame->update_army(army);
		frame->update_army(this);

		bool is_quick_combat = false;

		if (!use_quick_combat() && get_owner() == NULL && army->is_local_human())
		{
			if (army->ai_value() >= ai_value() * 5.0)
			{
				t_counted_ptr<t_dialog_enemy_runs> dialog = new t_dialog_enemy_runs(frame);

				dialog->run_modal();
				gives_up = dialog->enemy_ran();
				is_quick_combat = dialog->use_quick_combat();
			}
		}

		t_counted_ptr<t_army>           self = this;
		t_counted_ptr<t_combat_context> context;

		context = new t_combat_context_army(army, this, origin);
		run_combat(*context, gives_up, is_quick_combat);
		return;
	}
	if ((get_owner() == NULL || get_owner()->is_computer()) && get_owner() == army->get_owner())
	{
		if (m_is_graveyard)
			reinforce_army(get_map()->get_ai(), army->get_creatures(), get_creatures());
		else if (army->is_graveyard())
			reinforce_army(get_map()->get_ai(), get_creatures(), army->get_creatures());
		else
		{
			bool is_left_stronger;

			shuffle_armies(get_map()->get_ai(), get_creatures(), army->get_creatures(), is_left_stronger, true);
		}
		return;
	}
	if (!get_map()->is_open(get_position(), *this) || !get_map()->is_open(army->get_position(), *army))
	{
		DATA_AT(0x00a99b48)
		static t_external_string const k_text_gate_present("gate_present.army");

		ok_dialog(k_text_gate_present);
	}
	else
		frame->run_army_dialog(this, army, t_creature_array::k_no_slot, true, t_handler());
}

// The army has attacked this one.
VA(0x00522e20, 0x3c1)
void t_army::on_combat_end(t_army* army, t_combat_result result, t_creature_array* losses, t_adventure_frame* frame)
{
	t_counted_ptr<t_army>            self = this;
	t_counted_ptr<t_adventure_frame> frame_reference = frame;

	army->set_action(k_adv_actor_action_wait);
	frame->reset_pathfinder();
	if (army->is_boat() && army->get_creatures().empty())
		frame->destroy_army(army);
	else
		frame->update_army(army);
	if (is_boat() && get_creatures().empty())
		frame->destroy_army(this);
	else
		frame->update_army(this);
	if (attacker_lost(result) && m_map != NULL && army->get_owner_number() < 0)
		m_map->add_respawn_point(army->get_respawn_data());
	if (defender_lost(result) && m_map != NULL && get_owner_number() < 0)
		m_map->add_respawn_point(get_respawn_data());
	if (result == k_combat_result_both_lost)
	{
		if (!m_map->is_game_over())
			execute_script(k_army_event_lose_combat, army);
		if (!m_map->is_game_over())
			army->execute_script(k_army_event_lose_combat, this);
	}
	else if (attacker_lost(result))
	{
		if (!m_map->is_game_over())
			execute_script(k_army_event_win_combat, army);
		if (!m_map->is_game_over())
			army->execute_script(k_army_event_lose_combat, this);
	}
	else
	{
		if (!m_map->is_game_over())
			execute_script(k_army_event_lose_combat, army);
		if (!m_map->is_game_over())
			army->execute_script(k_army_event_win_combat, this);
	}
	if (m_map != NULL)
		m_map->get_ai().reset_danger();
}

VA(0x005231f0, 0x28)
void t_army::set_in_combat(bool in_combat)
{
	if (m_in_combat == in_combat)
		return;

	on_move_begin();
	m_in_combat = in_combat;
	on_move_end();
}

VA(0x00523220, 0x3a)
int t_army::get_next_step_cost() const
{
	if (m_path.empty())
		return 0;
	return m_path.back().move_cost - m_partial_movement;
}

void t_army::update_frame()
{
	t_adventure_frame* frame = get_adventure_frame();

	if (frame->get_selected_army() == this)
	{
		frame->update_armies();
		frame->update_army();
	}
}

VA(0x00523260, 0x4)
int t_army::get_owner_number() const
{
	return m_owner_number;
}

VA(0x00523270, 0x26)
t_player_color t_army::get_owner_color() const
{
	t_player* owner = get_owner();

	if (owner != NULL)
		return owner->get_color();
	return m_initial_color;
}

VA(0x005232a0, 0x29)
t_player_color t_army::get_player_color() const
{
	return get_owner_color();
}

VA(0x005232d0, 0x6)
int t_army::get_version() const
{
	return k_version;
}

// Retail bug: that the army sleeps is not saved, so it is awake after a game is loaded.
VA(0x005232e0, 0x32a)
bool t_army::write_object(std::streambuf& stream) const
{
	t_actor::write_object(stream);
	put<signed char>(stream, m_owner_number);
	put<signed char>(stream, m_boat_type);
	t_creature_array::write(stream);
	::write(stream, &m_destination, sizeof(m_destination));
	put<unsigned short>(stream, t_abstract_script_action::get_version());
	if (!write_built_in_events(stream) || !write_events(stream, m_timed_events) || !write_events(stream, m_triggerable_events)
	    || !write_events(stream, m_continuous_events))
		return false;
	put<signed char>(stream, m_initial_alignment);
	put<int>(stream, m_initial_creature_experience);
	put<int>(stream, m_initial_growth);
	put<int>(stream, m_initial_hero_experience);
	put<signed char>(stream, m_ai_wander_direction);
	put<unsigned char>(stream, m_ai_importance);
	return true;
}

// Retail bug: m_position is set only by place(), after this. So m_trigger_location is no place of
// the map, and after loading the army sets off the events of its cell once more, for example when
// its window is closed.
VA(0x00523640, 0x373)
bool t_army::read(std::streambuf& stream, int version)
{
	if (!t_actor::read(stream, version))
		return false;
	m_initial_color = k_player_gray;
	m_owner_number = get<signed char>(stream);
	if (version < k_version_with_boat)
		m_boat_type = k_town_none;
	else
		m_boat_type = t_town_type(get<signed char>(stream));
	if (version < k_version_with_initial_strength)
	{
		if (!read_version(stream, 0))
			return false;
	}
	else if (version < k_version_with_creature_array_version)
	{
		if (!read_version(stream, 1))
			return false;
	}
	else if (!t_creature_array::read(stream))
		return false;
	if (version >= k_version_with_bridges)
		::read(stream, &m_destination, sizeof(m_destination));
	else
	{
		t_level_map_point_2d destination;

		::read(stream, &destination, sizeof(destination));
		m_destination = t_adv_map_point(destination, false);
	}
	if (version >= k_version_with_events)
	{
		int script_version = get<unsigned short>(stream);

		if (!read_built_in_events(stream, version, script_version)
		    || !read_events(stream, version, script_version, m_timed_events)
		    || !read_events(stream, version, script_version, m_triggerable_events)
		    || !read_events(stream, version, script_version, m_continuous_events))
			return false;
	}
	if (version >= k_version_with_initial_strength)
	{
		m_initial_alignment = t_town_type(get<signed char>(stream));
		m_initial_creature_experience = get<int>(stream);
		m_initial_growth = get<int>(stream);
		m_initial_hero_experience = get<int>(stream);
	}
	else
		compute_initial_alignment_and_xp();
	if (version >= k_version_with_ai_wander_direction)
		m_ai_wander_direction = get<signed char>(stream);
	if (version < k_version_with_ai_importance)
		m_ai_importance = k_ai_importance_normal;
	else
		m_ai_importance = t_ai_importance(get<unsigned char>(stream));
	m_trigger_location = m_position;
	return true;
}

// They belong to the army and not to its creatures and heroes. An army that goes into a town or a
// sanctuary comes out as a new one, without events.
VA(0x005239c0, 0x6c)
void t_army::take_events(t_events& events)
{
	std::swap_ranges(events.m_built_in_events, events.m_built_in_events + k_army_scriptable_event_count, m_built_in_events);
	m_continuous_events.swap(events.m_continuous_events);
	m_timed_events.swap(events.m_timed_events);
	m_triggerable_events.swap(events.m_triggerable_events);
}

// The radius that a map gives does not count for an army that guards.
VA(0x00523a30, 0x525)
bool t_army::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version == 0)
		return true;
	if (version < 0 || version > k_map_version)
		return false;
	if (version >= k_army_map_version_with_owner)
	{
		m_initial_color = t_player_color(get<unsigned char>(stream));
		if (m_initial_color < 0 || m_initial_color >= k_player_color_count)
			return false;
	}
	else
		m_initial_color = k_player_gray;
	m_owner_number = k_no_player_number;
	if (version >= k_army_map_version_with_all_stacks)
	{
		if (!t_creature_array::read_from_map(stream))
			return false;
	}
	else
	{
		bool summary_only = get<unsigned char>(stream) != 0;

		if (!(summary_only ? read_summary_from_map(stream) : t_creature_array::read_from_map(stream)))
			return false;
	}
	if (version >= k_army_map_version_with_patrol)
	{
		if (version < k_army_map_version_with_optional_patrol || get<signed char>(stream) != 0)
		{
			set_patrol_type(t_patrol_type(get<signed char>(stream) + 1));
			set_patrol_radius(get<signed char>(stream));
			if (get_patrol_radius() < 0)
				set_patrol_type(k_patrol_none);
			if (get_patrol_type() == k_patrol_guard)
				set_patrol_radius(k_guard_radius);
		}
		else if (m_initial_color == k_player_gray)
		{
			set_patrol_type(k_patrol_guard);
			set_patrol_radius(k_guard_radius);
		}
		else
		{
			set_patrol_type(k_patrol_none);
			set_patrol_radius(k_unlimited_patrol_radius);
		}
	}
	if (version >= k_army_map_version_with_events)
	{
		t_events events;

		if (!events.read_from_map(stream, 0))
			return false;
		take_events(events);
	}
	if (version >= k_army_map_version_with_boat)
	{
		m_boat_type = t_town_type(get<signed char>(stream));
		if (m_boat_type != k_town_none && (m_boat_type < 0 || m_boat_type >= k_town_type_count))
			return false;
	}
	else
		m_boat_type = k_town_none;
	if (version < k_army_map_version_with_ai_importance)
		m_ai_importance = k_ai_importance_normal;
	else
		m_ai_importance = t_ai_importance(get<unsigned char>(stream));
	set_importance(m_ai_importance);
	if (version < k_army_map_version_with_start_creatures)
		m_add_start_creatures = false;
	else
		m_add_start_creatures = get<unsigned char>(stream) != 0;
	m_trigger_location = m_position;
	return true;
}

VA(0x00524070, 0x167)
void t_army::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_actor::place(map, point);
	map.add(this);

	t_player* owner = get_owner();

	if (owner != NULL)
	{
		add_to_owner_object_list();
		if (m_is_graveyard)
			add_to_owner_graveyard_list();
		else
			add_to_owner_army_list();

		t_float_object float_object(this);

		set_flag_color(owner->get_color());
	}
}

VA(0x005241e0, 0xc3)
void t_army::destroy()
{
	if (is_on_map())
	{
		remove_from_owner_graveyard_list();
		remove_from_owner_army_list();
		remove_from_owner_object_list();
		if (m_map != NULL)
			m_map->remove(this);
	}
	clear();
	t_actor::destroy();
}

VA(0x005242b0, 0xe6)
bool t_army::preplacement(t_adventure_map& map, int pass)
{
	if (!map.guards_can_move() && get_patrol_type() == k_patrol_guard)
		set_patrol_radius(k_guard_radius_in_place);

	t_player* player = map.get_player(m_initial_color);

	if (m_add_start_creatures && pass == k_first_preplacement_pass)
	{
		t_town_type alignment = k_town_none;

		if (player != NULL)
			alignment = player->get_alignment();
		else if (!empty())
			alignment = get_leader().get_alignment();
		else
			alignment = m_boat_type;
		if (alignment != k_town_none)
		{
			add_start_creature(*this, alignment, k_building_dwelling_1);
			add_start_creature(*this, alignment, k_building_dwelling_2);
		}
	}
	return t_creature_array::preplacement(map, pass, player);
}

// Evidence: the reference to the point decides the order of two additions in the number of its
// tile. The debug build copies the point twice too, but stores no reference.
VA(0x005243a0, 0x268)
void t_army::initialize(t_adventure_map& map)
{
	t_actor::initialize(map);

	t_float_object float_object(this);

	if (m_owner_number < 0 && m_initial_color != k_player_gray)
	{
		m_owner_number = map.get_or_add_player_number(m_initial_color);
		m_initial_color = k_player_gray;

		t_player* owner = get_owner();

		add_to_owner_lists();
		set_flag_color(owner->get_color());
		on_owner_changed(m_owner_number, k_no_player_number);
	}
	if (random(2) == 0)
		set_direction(k_direction_southeast);
	else
		set_direction(k_direction_southwest);

	if (map[get_position()].has_ramp())
	{
		t_adv_map_point position = get_position();

		position.on_bridge = true;
		t_actor::move(position);
	}
	m_initial_location = get_position();
	if (m_initial_creature_experience == -1)
		compute_initial_alignment_and_xp();
	enable_highlight(!empty() && m_owner_number < 0);
	if (m_map != NULL)
		m_map->cache_adventure_object_state(this);
}

// Evidence: the army floats only while its flag changes: the call that ends it stands before
// on_owner_changed in both builds.
VA(0x00524610, 0x21d)
void t_army::set_owner(int player_number)
{
	if (player_number == m_owner_number)
		return;
	if (get_map() != NULL)
	{
		remove_from_owner_lists();

		int old_owner_number = m_owner_number;

		m_owner_number = player_number;

		t_player*      owner = get_owner();
		t_player_color color;

		if (owner != NULL)
			color = owner->get_color();
		else
			color = k_player_gray;
		add_to_owner_lists();
		{
			t_float_object float_object(this);

			set_flag_color(color);
			enable_highlight(!empty() && owner == NULL);
		}
		on_owner_changed(m_owner_number, old_owner_number);
		process_timed_events(*get_map(), false);
	}
	else
		m_owner_number = player_number;
}

VA(0x00524830, 0x1b)
bool t_army::subimage_is_underlay(int subimage) const
{
	return m_is_graveyard && !m_position.on_bridge;
}

VA(0x00524850, 0x1b2)
bool t_army::blocks_army(t_creature_array const& army, t_path_search_type search_type) const
{
	if (&army == this || m_is_graveyard || army.is_graveyard())
		return false;
	if (search_type != k_path_search_visible)
	{
		if (search_type == k_path_search_nearby_space || search_type == k_path_search_caravan
		    || search_type == k_path_search_value || search_type == k_path_search_danger)
			return false;
		if (search_type == k_path_search_wandering || search_type == k_path_search_guarding
		    || search_type == k_path_search_enemy_attack || search_type == k_path_search_open
		    || search_type == k_path_search_move)
			return true;
		if (is_boat() && empty() && !army.is_boat())
			return false;
		return same_team(army.get_owner(), get_owner());
	}

	int team;

	if (army.get_owner_number() < 0)
		team = k_no_team;
	else
	{
		t_player* army_owner = army.get_owner();

		if (army_owner == NULL)
		{
			int owner_number = army.get_owner_number();

			army_owner = &get_map()->get_player(owner_number);
		}
		team = army_owner->get_team();
	}
	return is_visible_to(team);
}

namespace
{
	class t_graveyard_footprint : public t_footprint
	{
	private:
		virtual bool           are_any_cells_flat() const;
		virtual bool           are_any_cells_impassable() const;
		virtual t_map_point_2d get_size() const;
		virtual bool           is_cell_flat(t_map_point_2d const& point) const;
		virtual bool           is_cell_impassable(t_map_point_2d const& point) const;
		virtual bool           is_left_edge_trigger(t_map_point_2d const& point) const;
		virtual bool           is_right_edge_trigger(t_map_point_2d const& point) const;
		virtual bool           is_trigger_cell(t_map_point_2d const& point) const;
	};
}

VA(0x00524a10, 0x56)
t_footprint const& t_army::get_footprint() const
{
	if (m_is_graveyard)
	{
		DATA_AT(0x00a99b3c)
		static t_graveyard_footprint const footprint;

		return footprint;
	}
	return get_model();
}

bool t_army::is_removable() const
{
	return true;
}

VA(0x00524ac0, 0x3ed)
bool t_army::process_timed_events(t_adventure_map& map, bool new_day)
{
	bool result = false;
	int  count = m_timed_events.size();
	int  i;

	for (i = 0; i < count; i++)
	{
		t_counted_ptr<t_ownable_timed_event>& event = m_timed_events[i];

		if (event->is_active_on_day(map.get_day()) && &map.get_current_player() == get_owner()
		    && event->ownership_test(get_owner()))
		{
			if (new_day || !event->has_executed())
			{
				result = true;
				event->set_execution_flag();
				event->execute_effects(map.get_current_player(), get_adventure_frame());
				get_adventure_frame()->update();

				t_abstract_script_action const& script = event->get_script();

				script.execute(t_script_context_army(&map, this, get_owner(), NULL, NULL, &get_position(), NULL));
				if (map.is_game_over())
					return false;
				get_adventure_frame()->update();
				post_execute_validate(this);
				if (t_abstract_script_action::pending_removal())
				{
					t_abstract_script_action::clear_removal();
					event = new t_ownable_timed_event;
				}
			}
		}
		else if (new_day)
			event->clear_execution_flag();
	}
	for (i = 0; i < k_size; i++)
	{
		t_hero* hero = (*this)[i].get_hero();

		if (hero != NULL && hero->process_timed_events(map, this, get_owner(), &get_position(), new_day))
		{
			if (map.is_game_over())
				break;
			get_adventure_frame()->update();
			post_execute_validate(this);
			result = true;
		}
		if (map.is_game_over())
			break;
	}
	return result;
}

VA(0x00524eb0, 0x315)
bool t_army::process_continuous_events(t_adventure_map& map)
{
	bool result = false;
	int  count = m_continuous_events.size();
	int  i;

	for (i = 0; i < count; i++)
	{
		t_counted_ptr<t_ownable_continuous_event>& event = m_continuous_events[i];

		if ((!event->get_run_only_during_owners_turn() || &map.get_current_player() == get_owner())
		    && event->ownership_test(get_owner()))
		{
			result = true;

			t_abstract_script_action const& script = event->get_script();

			script.execute(t_script_context_army(&map, &get_creatures(), get_owner(), NULL, NULL, &get_position(), NULL));
			if (map.is_game_over())
				return false;
			get_adventure_frame()->update();
			post_execute_validate(this);
			if (t_abstract_script_action::pending_removal())
			{
				t_abstract_script_action::clear_removal();
				event = new t_ownable_continuous_event;
			}
		}
	}
	for (i = 0; i < k_size; i++)
	{
		t_hero* hero = (*this)[i].get_hero();

		if (hero != NULL && hero->process_continuous_events(map, &get_creatures(), get_owner(), &get_position()))
		{
			get_adventure_frame()->update_army(this);
			result = true;
		}
	}
	return result;
}

VA(0x005251d0, 0x35b)
bool t_army::process_triggerable_events(t_adventure_map& map, std::string const& name)
{
	bool result = false;
	int  count = m_triggerable_events.size();
	int  i;

	for (i = 0; i < count; i++)
	{
		t_counted_ptr<t_ownable_triggerable_event>& event = m_triggerable_events[i];

		if (string_insensitive_compare(event->get_name(), name) == 0 && event->ownership_test(get_owner()))
		{
			result = true;
			event->execute_effects(map.get_current_player(), get_adventure_frame());
			get_adventure_frame()->update();

			t_abstract_script_action const& script = event->get_script();

			script.execute(t_script_context_army(&map, this, get_owner(), NULL, NULL, &get_position(), NULL));
			if (map.is_game_over())
				return false;
			get_adventure_frame()->update();
			post_execute_validate(this);
			if (t_abstract_script_action::pending_removal())
			{
				t_abstract_script_action::clear_removal();
				event = new t_ownable_triggerable_event;
			}
		}
	}
	for (i = 0; i < k_size; i++)
	{
		t_hero* hero = (*this)[i].get_hero();

		if (hero != NULL && hero->process_triggerable_events(map, name, this, get_owner(), &get_position()))
		{
			get_adventure_frame()->update_army(this);
			result = true;
		}
	}
	return result;
}

VA(0x00525530, 0x22)
int t_army::get_subimage_depth_offset(int subimage) const
{
	int result = t_actor::get_subimage_depth_offset(subimage);

	if (m_position.on_bridge)
		result--;
	return result;
}

VA(0x00525560, 0x7)
int t_army::get_scouting_range() const
{
	return m_scouting_range;
}

VA(0x00525570, 0x2f)
int t_army::compute_scouting_range() const
{
	int       result = t_creature_array::compute_scouting_range();
	int const k_minimum = 3;

	if (is_boat() && result <= k_minimum)
		return k_minimum;
	return result;
}

VA(0x005255a0, 0x28)
void t_army::update_scouting_range()
{
	int new_range = compute_scouting_range();

	if (new_range == m_scouting_range)
		return;

	int old_range = m_scouting_range;

	m_scouting_range = new_range;
	on_scouting_range_changed(new_range, old_range);
}

VA(0x005255d0, 0x132)
bool t_army::is_triggered_by(t_creature_array const& army) const
{
	if (&army == this)
		return false;
	if (m_is_graveyard)
		return army.get_owner_number() == get_owner_number();
	if (!same_team(get_owner(), army.get_owner()))
		return true;
	if (!get_map()->is_open(get_position(), *this))
		return false;
	return true;
}

VA(0x00525710, 0x10)
void t_army::read_postplacement(t_adventure_map& map)
{
	t_actor::read_postplacement(map);
	t_creature_array::read_postplacement(map);
}

VA(0x00525720, 0x13d)
bool t_army::read_built_in_events(std::streambuf& stream, int version, int script_version)
{
	assert(version >= 4);

	t_army_scriptable_event type;

	for (type = k_army_event_begin_combat; type < k_army_scriptable_event_count; enum_incr(type))
	{
		t_counted_ptr<t_ownable_built_in_event> event = new t_ownable_built_in_event;

		if (!event->read(stream, script_version))
			return false;
		m_built_in_events[type] = event;
	}
	return true;
}

bool t_army::write_built_in_events(std::streambuf& stream) const
{
	t_army_scriptable_event type;

	for (type = k_army_event_begin_combat; type < k_army_scriptable_event_count; enum_incr(type))
	{
		if (!m_built_in_events[type]->write(stream))
			return false;
	}
	return true;
}

VA(0x00525860, 0x2f8)
void t_army::execute_script(t_army_scriptable_event event_type, t_army* other_army)
{
	// Chosen for the match, not proven: the debug build copies a parameter of 4 bytes here; which
	// one, and the name, is ours.
	int index = event_type;

	assert(event_type >= 0);
	assert(event_type < k_army_scriptable_event_count);

	t_counted_ptr<t_ownable_built_in_event>& event = m_built_in_events[index];

	if (!event->ownership_test(get_owner()))
		return;

	t_counted_ptr<t_adventure_frame> frame = get_adventure_frame();

	event->execute_effects(get_map()->get_current_player(), get_adventure_frame());
	frame->update();

	t_abstract_script_action const& script = event->get_script();

	script.execute(t_script_context_army(get_map(), &get_creatures(), get_owner(), &other_army->get_creatures(),
	                                     other_army->get_owner(), &get_position(), NULL));
	if (get_map()->is_game_over())
		return;
	frame->update();
	post_execute_validate(this);
	post_execute_validate(other_army);
	if (t_abstract_script_action::pending_removal())
	{
		t_abstract_script_action::clear_removal();
		event = new t_ownable_built_in_event;
	}
	get_map()->process_continuous_events(frame);
	frame->update();
}

VA(0x00525b60, 0xf)
bool t_army::is_boat() const
{
	return m_boat_type != k_town_none;
}

VA(0x00525b70, 0x3b)
void t_army::expend_all_movement()
{
	t_creature_array::expend_all_movement();
	update_frame();
}

VA(0x00525bb0, 0x42)
void t_army::expend_most_movement(int remaining)
{
	t_creature_array::expend_most_movement(remaining);
	update_frame();
}

VA(0x00525c00, 0x42)
void t_army::change_movement(int amount)
{
	t_creature_array::change_movement(amount);
	update_frame();
}

void t_army::expend_embarkation_movement()
{
	if (!has_seamans_hat())
		expend_all_movement();
}

VA(0x00525c50, 0xb7)
t_respawn_point t_army::get_respawn_data() const
{
	return t_respawn_point(m_initial_alignment, m_initial_creature_experience, m_initial_growth, m_initial_hero_experience,
	                       m_map != NULL && m_map->is_ocean(m_initial_location), m_patrol_radius, m_patrol_type,
	                       m_initial_location);
}

VA(0x00525d10, 0x11b)
void t_army::compute_initial_alignment_and_xp()
{
	int experience[k_town_type_count];
	int i;
	int best;

	for (i = 0; i < k_town_type_count; i++)
		experience[i] = 0;
	m_initial_creature_experience = 0;
	m_initial_hero_experience = 0;
	m_initial_growth = 0;
	for (i = 0; i < k_size; i++)
	{
		t_creature_stack& stack = (*this)[i];

		experience[stack.get_alignment()] += stack.get_experience_value(k_whole_stack);
		if (stack.get_hero() != NULL)
			m_initial_hero_experience += stack.get_experience_value(k_whole_stack);
		else
		{
			t_creature* creature = stack.get_creature();

			if (creature != NULL)
			{
				m_initial_creature_experience += creature->get_experience_value(k_whole_stack);

				t_creature_traits const& traits = get_traits(creature->get_creature_type());

				m_initial_growth += traits.growth * traits.experience / k_days_in_week;
			}
		}
	}
	best = -1;
	for (i = 0; i < ELEMENTS_OF(experience); i++)
	{
		if (experience[i] > best)
		{
			best = experience[i];
			m_initial_alignment = t_town_type(i);
		}
	}
}

VA(0x00525e30, 0x131)
t_army::t_events::t_events()
{
	std::fill(m_built_in_events, m_built_in_events + k_army_scriptable_event_count,
	          t_counted_ptr<t_ownable_built_in_event>(new t_ownable_built_in_event));
}

VA(0x00525f70, 0x61)
bool t_army::t_events::read_from_map(std::streambuf& stream, int version)
{
	return read_built_in_events_from_map(stream, version) && read_events_from_map(stream, version, m_timed_events)
	       && read_events_from_map(stream, version, m_triggerable_events)
	       && read_events_from_map(stream, version, m_continuous_events);
}

VA(0x00525fe0, 0x121)
bool t_army::t_events::read_built_in_events_from_map(std::streambuf& stream, int version)
{
	t_army_scriptable_event type;

	for (type = k_army_event_begin_combat; type < k_army_scriptable_event_count; enum_incr(type))
	{
		t_counted_ptr<t_ownable_built_in_event> event = new t_ownable_built_in_event;

		if (!event->read_from_map(stream))
			return false;
		m_built_in_events[type] = event;
	}
	return true;
}

VA(0x00526110, 0x149)
bool t_army::is_visible_to(int team) const
{
	if (is_boat() && empty())
		return true;
	if (!get_enable_shroud())
		return true;

	t_player* owner = get_owner();

	if (owner != NULL && owner->get_team() == team)
		return true;

	t_adventure_tile const& tile = (*get_map())[get_position()];

	if (tile.get_visibility(team) != k_tile_visible)
		return false;
	if (m_in_combat)
		return true;
	return get_stealth_level() <= tile.get_anti_stealth(team);
}

bool t_army::can_be_hidden() const
{
	return true;
}

VA(0x00526260, 0x7)
int t_army::ai_get_wander_direction() const
{
	return m_ai_wander_direction;
}

VA(0x00526270, 0xd)
void t_army::ai_set_wander_direction(int direction)
{
	m_ai_wander_direction = direction;
}

// What it is worth to the computer to send `army` to this one. An army of its own with only
// dead in it counts three times its worth plus that of 2500 gold, but nothing if the visitor
// has heroes and no room for one more. A living army of its own counts what an exchange of
// creatures gains; if that is under a fifth of the stronger army or the way costs more than
// 500, only the last army to move goes, for 5% of it. A foreign army counts as the combat,
// scaled by the aggression towards its owner, plus the bounty on it, and as nothing if stealth
// hides it from the visitor's team.
VA(0x00526280, 0x2b1)
float t_army::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	if (army.get_owner() == get_owner())
	{
		float value;

		if (is_graveyard())
		{
			if (!army.can_add_hero() && army.get_hero_count() != 0)
				return 0.0f;
			else
			{
				value = ai_value_including_dead() * 3.0f;
				value += get_owner()->get_material_value(k_gold) * 2500.0f;
			}
		}
		else
		{
			float own_value = get_creatures().ai_value();
			float army_value = army.ai_value();

			if (own_value == 0.0f || army_value == 0.0f)
				return 0.0f;
			else
			{
				value = ai.get_cache().value_of_creature_swap(ai, *this, army);
				if (value == 0.0f)
					return 0.0f;

				float larger_value = std::_cpp_max(own_value, army_value);
				float ratio = value / larger_value;

				if (move_cost > 5 * k_basic_terrain_cost || ratio < 0.2f)
				{
					if (ai.moving_last_army())
						value *= 0.05f;
					else
						return 0.0f;
				}
			}
		}
		return value;
	}
	else
	{
		t_adventure_map const*  map = get_map();
		t_adventure_tile const& tile = (*map)[get_position()];
		int                     team;

		if (army.get_owner() == NULL)
			team = k_no_team;
		else
			team = army.get_owner()->get_team();
		if (get_stealth_level() > tile.get_anti_stealth(team))
			return 0.0f;

		float scale = ai.scale_for_combat_aggression(army.get_owner(), get_owner());

		if (scale == 0.0f)
			return 0.0f;
		return value_of_combat(&army, &get_creatures()) * scale + m_ai_data_cache->get_bounty();
	}
}

VA(0x00526540, 0x14)
void t_army::on_begin_turn()
{
	t_creature_array::on_begin_turn();
	t_actor::on_begin_turn();
}

VA(0x00526560, 0x14)
void t_army::on_end_turn()
{
	t_creature_array::on_end_turn();
	t_actor::on_end_turn();
}

VA(0x00526580, 0x10)
t_adv_object_icon_type t_army::get_icon_type() const
{
	return empty() ? k_adv_object_icon_none : k_adv_object_icon_army;
}

int t_army::get_attack_range() const
{
	return 2;
}

VA(0x00526590, 0x8)
t_skill_mastery t_army::get_anti_stealth_level() const
{
	return t_creature_array::get_anti_stealth_level();
}

VA(0x005265a0, 0x3fa)
void t_army::trigger_events()
{
	t_counted_ptr<t_army> self = this;

	if (!is_on_map() || empty())
		return;
	if (m_trigger_location == m_position)
		return;

	t_counted_ptr<t_adventure_map> map = get_map();
	t_adv_map_point                position = m_position;
	t_adventure_tile&              tile = map->get_adv_tile(position);

	m_trigger_location = m_position;
	if (tile.is_trigger(position.on_bridge))
	{
		int const* trigger = tile.triggers_begin(position.on_bridge);
		int const* end = tile.triggers_end(position.on_bridge);

		std::vector<t_counted_ptr<t_adventure_object> > objects;

		while (trigger != end)
			objects.push_back(t_counted_ptr<t_adventure_object>(&map->get_adv_object(*trigger++)));

		bool                                                      triggered = false;
		std::vector<t_counted_ptr<t_adventure_object> >::iterator object = objects.begin();
		std::vector<t_counted_ptr<t_adventure_object> >::iterator objects_end = objects.end();

		while (object != objects_end && !map->is_game_over())
		{
			if ((*object++)->trigger_event(*this))
				triggered = true;
			if (map->is_game_over())
				return;
			if (!is_on_map() || position != m_position)
				break;
		}
		if (!map->is_game_over() && triggered && get_adventure_frame() != NULL)
			get_adventure_frame()->update();
	}
}

VA(0x005269a0, 0x95)
bool t_army::trigger_event(t_army& army)
{
	// Chosen for the match, not proven: the debug build has 7 bytes here that nothing
	// reads; the name is ours.
	int count = 0;

	if (m_is_graveyard)
	{
		t_player* player = army.get_owner();

		if (player != NULL && player->is_computer() && player == get_owner())
		{
			bool is_left_stronger;

			shuffle_armies(get_map()->get_ai(), army.get_creatures(), get_creatures(), is_left_stronger, true);
			return true;
		}
	}
	return false;
}

VA(0x00526a40, 0x2b)
bool t_army::select_on_map()
{
	t_adventure_frame* frame = get_adventure_frame();

	if (frame == NULL)
		return false;
	frame->select_army(this);
	return true;
}

bool t_graveyard_footprint::are_any_cells_flat() const
{
	return false;
}

bool t_graveyard_footprint::are_any_cells_impassable() const
{
	return false;
}

VA(0x00526a70, 0x14)
t_map_point_2d t_graveyard_footprint::get_size() const
{
	return t_map_point_2d(1, 1);
}

bool t_graveyard_footprint::is_cell_flat(t_map_point_2d const& point) const
{
	return false;
}

bool t_graveyard_footprint::is_cell_impassable(t_map_point_2d const& point) const
{
	return false;
}

bool t_graveyard_footprint::is_left_edge_trigger(t_map_point_2d const& point) const
{
	return true;
}

bool t_graveyard_footprint::is_right_edge_trigger(t_map_point_2d const& point) const
{
	return true;
}

bool t_graveyard_footprint::is_trigger_cell(t_map_point_2d const& point) const
{
	return true;
}

namespace
{
	template <class t_event>
	bool read_events(std::streambuf& stream, int version, int script_version, std::vector<t_counted_ptr<t_event> >& events)
	{
		assert(version >= 4);

		int                                  count = get<unsigned short>(stream);
		std::vector<t_counted_ptr<t_event> > new_events;

		new_events.reserve(count);
		while (count > 0)
		{
			t_counted_ptr<t_event> event = new t_event;

			if (!event->read(stream, script_version))
				return false;
			new_events.push_back(event);
			count--;
		}
		events.swap(new_events);
		return true;
}

template <class t_event>
bool read_events_from_map(std::streambuf& stream, int version, std::vector<t_counted_ptr<t_event> >& events)
{
	int                                  count = get<unsigned short>(stream);
	std::vector<t_counted_ptr<t_event> > new_events;

	new_events.reserve(count);
	while (count > 0)
	{
		t_counted_ptr<t_event> event = new t_event;

		if (!event->read_from_map(stream))
			return false;
		new_events.push_back(event);
		count--;
	}
	events.swap(new_events);
	return true;
}

template <class t_event>
bool write_events(std::streambuf& stream, std::vector<t_counted_ptr<t_event> > const& events)
{
	put<unsigned short>(stream, events.size());

	std::vector<t_counted_ptr<t_event> >::const_iterator end = events.end();
	std::vector<t_counted_ptr<t_event> >::const_iterator event;

	for (event = events.begin(); event != end; ++event)
	{
		if (!(*event)->write(stream))
			return false;
	}
	return true;
}

} // namespace
