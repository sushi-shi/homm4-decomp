// What the spells of the adventure map do, and what the player reads if one cannot be cast.
#include "precompiled.h"

#include "adventure_frame.h"

#include <assert.h>
#include <stdlib.h>
#include <string>
#include <vector>

#include "adventure_events_spells_effect.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "adventure_spell_effect.h"
#include "adventure_spell_targeter.h"
#include "army.h"
#include "army_array.h"
#include "artifact_props.h"
#include "combat_sounds.h"
#include "dialog_adv_spell_target.h"
#include "external_string.h"
#include "hero.h"
#include "player.h"
#include "random.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "spell_properties.h"
#include "spellbook_window.h"
#include "town.h"

// Evidence: the places of the asserts and the lengths of their conditions are those of the debug
// build, the words are ours.

// Why the town gate does not work, on the adventure map and in combat.
extern t_external_string const k_text_spells_no_town;
extern t_external_string const k_text_spells_town_blocked;

namespace
{

typedef t_artifact_prop::t_effect<t_artifact_prop::t_spell_charges_base, k_artifact_effect_spell_charges> t_spell_charges;

// Always returns false.
VA(0x005055c0, 0x1d1)
bool fail_to_cast_spell(std::string const& text, t_spellbook_window_data const& data)
{
	ok_dialog(replace_keywords(text, "%spell_name", get_spell_name(data.spell)));
	return false;
}

// An empty boat of the player, of those on the same level if there is one. NULL without any.
VA(0x005057a0, 0x109)
t_army* find_nearest_owned_boat(t_adventure_map& map, int player_number, t_level_map_point_2d const& point)
{
	t_army*                                     result = NULL;
	std::list<t_counted_ptr<t_army> >::iterator it = map.get_armies_begin();
	std::list<t_counted_ptr<t_army> >::iterator end = map.get_armies_end();
	int                                         best_level_distance;
	int                                         best_distance;

	for (; it != end; ++it)
	{
		t_army* army = *it;

		if (!army->is_boat() || army->get_owner_number() != player_number || !army->get_creatures().empty())
			continue;

		t_level_map_point_2d offset = army->get_position() - point;
		int                  distance = offset.row * offset.row + offset.column * offset.column;
		int                  level_distance = offset.level >= 0 ? offset.level : -offset.level;

		if (result == NULL || level_distance < best_level_distance
		    || (level_distance == best_level_distance && distance < best_distance))
		{
			result = army;
			best_distance = distance;
			best_level_distance = level_distance;
		}
	}
	return result;
}

// Takes the spell points of the hero, the potion or the charge of the artifact with
// which the spell was cast.
VA(0x005058b0, 0x1b3)
void pay_cost(t_creature_stack& caster, t_spellbook_window_data const& data)
{
	if (!data.is_artifact)
	{
		t_hero* hero = caster.get_hero();
		int     cost = caster.get_spell_cost(data.spell);
		int     points = hero->get_spell_points() - cost;

		hero->set_spell_points(points);
		return;
	}
	if (data.slot == k_artifact_slot_none)
	{
		assert(data.backpack_index >= 0);
		caster.remove_backpack(data.backpack_index);
		return;
	}

	t_artifact const&             artifact = caster.get_artifact(data.slot);
	t_artifact_effect_list const& effects = artifact.get_effects();

	for (int i = effects.size() - 1; i >= 0; i--)
	{
		t_artifact_effect* effect = effects[i];

		if (effect->get_effect() != k_artifact_effect_spell_charges)
			continue;

		t_spell_charges* charges = dynamic_cast<t_spell_charges*>(effect);

		if (charges == NULL)
			continue;

		t_spell spell = charges->get_spell();

		if (spell != data.spell)
			continue;
		charges->use_spell_points(get_spell_cost(data.spell));
		return;
	}
	assert(false);
}

VA(0x00505a70, 0xd3)
void play_sound(t_spell spell)
{
	assert(spell >= 0 && spell < k_spell_count);

	t_cached_ptr<t_sound> sound = get_combat_sound(spell);

	if (sound.get() != NULL)
		sound->play(get_sound_volume());
}

// The player chooses the army that the mire slows down.
class t_mire_targeter : public t_adventure_spell_targeter
{
public:
	t_mire_targeter(t_adventure_frame& frame, t_creature_array& army, int caster, t_spellbook_window_data const& data);

	virtual void cast_spell(t_adventure_map_window& window, t_screen_point const& point);
	virtual bool is_valid_target(t_adventure_map_window const& window, t_screen_point const& point);

private:
	static t_army* get_army_ptr(t_adventure_map_window const& window, t_screen_point const& point);

	void apply(t_army& army) const;
	bool is_targetable(t_army const& army) const;

	t_creature_array&       m_army;
	int                     m_caster;
	t_adventure_frame&      m_frame;
	t_spellbook_window_data m_data;
}; // SIZE(t_mire_targeter, 0x30)

t_mire_targeter::t_mire_targeter(t_adventure_frame& frame, t_creature_array& army, int caster,
                                 t_spellbook_window_data const& data)
	: m_army(army), m_caster(caster), m_frame(frame), m_data(data)
{
	// Evidence: the length of the condition is that of the debug build, the words are ours.
	assert(data.spell == k_spell_mire);
}

VA(0x00505b70, 0x42)
void t_mire_targeter::cast_spell(t_adventure_map_window& window, t_screen_point const& point)
{
	t_army* army = get_army_ptr(window, point);

	if (army != NULL)
		apply(*army);
}

VA(0x00505bc0, 0x51)
bool t_mire_targeter::is_valid_target(t_adventure_map_window const& window, t_screen_point const& point)
{
	t_army* army = get_army_ptr(window, point);

	return army != NULL && is_targetable(*army);
}

t_army* t_mire_targeter::get_army_ptr(t_adventure_map_window const& window, t_screen_point const& point)
{
	t_adventure_object* object = window.get_object(point);

	if (object == NULL)
		return NULL;
	return dynamic_cast<t_army*>(object);
}

VA(0x00505c20, 0x316)
void t_mire_targeter::apply(t_army& army) const
{
	if (!is_targetable(army))
		return;

	t_creature_array& creatures = army.get_creatures();
	bool              affected = false;
	bool              resisted = false;
	int               dampener_bonus = army.get_magic_dampener_bonus();

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		if (creatures[i].get_number() <= 0 || creatures[i].is_spell_active(k_spell_mire))
			continue;
		if (random(100) >= creatures[i].get_magic_resistance(dampener_bonus, k_spell_mire))
		{
			creatures[i].set_spell(k_spell_mire, true);
			affected = true;
		}
		else
			resisted = true;
	}
	if (resisted)
	{
		t_counted_ptr<t_adv_magic_resistance_effect> effect = new t_adv_magic_resistance_effect(army);

		play_sound(k_spell_magic_resistance);
		effect->run_modal();
		army.get_map()->record_adv_spell_effect(&army, k_spell_effect_magic_resistance, true);
	}
	if (affected)
	{
		t_counted_ptr<t_adv_mire_effect> effect = new t_adv_mire_effect(army);

		play_sound(k_spell_mire);
		effect->run_modal();
		army.get_map()->record_adv_spell_effect(&army, k_spell_effect_mire, true);
	}
	pay_cost(m_army[m_caster], m_data);
	m_frame.update();
}

// An army of another team not more than 15 cells from the caster, with a creature that may be
// affected.
VA(0x00505f40, 0x13a)
bool t_mire_targeter::is_targetable(t_army const& army) const
{
	if (!same_team(army.get_owner(), m_army.get_owner()))
	{
		int const            k_range = 15; // cells
		t_level_map_point_2d position = army.get_position();
		t_level_map_point_2d caster_position = m_army.get_position();

		if (position.level == caster_position.level && distance(position - caster_position) <= k_range)
		{
			t_creature_array const& creatures = army.get_creatures();
			int                     dampener_bonus = army.get_magic_dampener_bonus();

			for (int i = 0; i < t_creature_array::k_size; i++)
			{
				if (creatures[i].get_number() > 0 && !creatures[i].is_spell_active(k_spell_mire)
				    && creatures[i].get_magic_resistance(dampener_bonus, k_spell_mire) < 100)
					return true;
			}
		}
	}
	return false;
}

} // namespace

DATA_AT(0x00a99a40)
static t_external_string const k_text_no_spell_targets("no_spell_targets.misc");

// All creatures of the army that are not yet under the spell can go farther today.
VA(0x00506190, 0x2ba)
bool t_adventure_frame::cast_endurance(t_creature_array& army, int caster, t_spellbook_window_data const& data)
{
	assert(caster >= 0 && caster < t_creature_array::k_size);

	int const                      k_extra_movement = 300; // three cells of a dirt road
	std::vector<t_creature_stack*> targets;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		if (army[i].get_number() > 0 && !army[i].is_dead() && !army[i].is_spell_active(k_spell_endurance))
			targets.push_back(&army[i]);
	}
	if (targets.empty())
		return fail_to_cast_spell(k_text_no_spell_targets, data);

	std::vector<t_creature_stack*>::iterator it = targets.begin();
	std::vector<t_creature_stack*>::iterator end = targets.end();

	for (; it != end; ++it)
	{
		t_creature_stack& stack = **it;

		stack.set_spell(k_spell_endurance, true);
		stack.change_raw_adventure_movement(k_extra_movement);
	}
	pay_cost(army[caster], data);
	play_sound(k_spell_endurance);
	if (&army == m_selected_army)
	{
		reset_pathfinder();
		refresh_path();
	}
	update();
	return true;
}

DATA_AT(0x00a99a28)
static t_external_string const k_text_no_healing("no_healing.misc");

VA(0x00506560, 0x395)
bool t_adventure_frame::cast_healing(t_creature_array& army, int caster, t_spellbook_window_data const& data)
{
	t_creature_stack&    stack = army[caster];
	std::vector<t_hero*> heroes;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		if (army[i].get_number() > 0 && !army[i].is_dead() && army[i].get_wounds() > 0)
			heroes.push_back(army[i].get_hero());
	}
	if (heroes.empty())
		return fail_to_cast_spell(k_text_no_healing, data);

	t_hero* target = NULL;

	if (heroes.size() == 1)
		target = heroes.front();
	else
	{
		t_counted_ptr<t_dialog_healing_target> dialog;

		dialog = new t_dialog_healing_target(this, heroes, data.spell, this);
		if (!dialog->run_modal())
			return false;
		target = dialog->get_target();
	}

	int power = stack.get_spell_power(data.spell, army.get_grail_data(), k_whole_stack);
	int wounds = target->get_wounds();

	if (data.spell == k_spell_regeneration)
		power = wounds;
	if (wounds < power)
		power = wounds;
	wounds -= power;
	target->set_wounds(wounds);
	pay_cost(stack, data);
	play_sound(data.spell);
	update();
	return true;
}

DATA_AT(0x00a99a10)
static t_external_string const k_text_no_mana("no_mana.misc");

VA(0x00506ee0, 0x371)
bool t_adventure_frame::cast_mana(t_creature_array& army, int caster, t_spellbook_window_data const& data)
{
	// Evidence: as in the constructor of t_mire_targeter.
	assert(data.spell == k_spell_mana);

	t_creature_stack&    stack = army[caster];
	std::vector<t_hero*> heroes;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		if (army[i].get_number() <= 0 || army[i].is_dead())
			continue;

		t_hero* hero = army[i].get_hero();

		if (hero != NULL)
			heroes.push_back(hero);
	}
	if (heroes.empty())
		return fail_to_cast_spell(k_text_no_mana, data);

	t_hero* target = NULL;

	if (heroes.size() == 1)
		target = heroes.front();
	else
	{
		t_counted_ptr<t_dialog_mana_target> dialog;

		dialog = new t_dialog_mana_target(this, heroes, data.spell, this);
		if (!dialog->run_modal())
			return false;
		target = dialog->get_target();
	}

	int power = get_basic_spell_power(k_spell_mana, 0, 100);
	int points = target->get_spell_points() + power;

	target->set_spell_points(points);
	pay_cost(stack, data);
	play_sound(k_spell_mana);
	update();
	return true;
}

// Retail bug: dead heroes have wounds too and are not left out in front of the question whether
// anybody is wounded. So with a dead hero and nobody else to heal the spell is paid for nothing.
// Divine Intervention does not bring dead heroes back here, although its text says so.
VA(0x00507440, 0x2b0)
bool t_adventure_frame::cast_mass_healing(t_creature_array& army, int caster, t_spellbook_window_data const& data)
{
	t_creature_stack&    stack = army[caster];
	std::vector<t_hero*> heroes;
	int                  i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (army[i].get_number() > 0 && army[i].get_wounds() > 0)
			heroes.push_back(army[i].get_hero());
	}
	if (heroes.empty())
		return fail_to_cast_spell(k_text_no_healing, data);

	int power = stack.get_spell_power(data.spell, army.get_grail_data(), k_whole_stack);

	pay_cost(stack, data);
	play_sound(k_spell_heal);
	for (i = 0; i < heroes.size(); i++)
	{
		t_hero* hero = heroes[i];

		if (hero->is_dead())
			continue;

		int wounds = hero->get_wounds();

		if (wounds < power)
			wounds = 0;
		else
			wounds -= power;
		hero->set_wounds(wounds);
	}
	update();
	return true;
}

DATA_AT(0x00a999f8)
static t_external_string const k_text_not_adjacent_to_water("not_adjacent_to_water.misc");
DATA_AT(0x00a999e0)
static t_external_string const k_text_no_boats_available("no_boats_available.misc");

VA(0x00507910, 0x450)
bool t_adventure_frame::cast_summon_boat(t_creature_array& army, int caster, t_spellbook_window_data const& data)
{
	assert(caster >= 0 && caster < t_creature_array::k_size);

	t_army* caster_army = army.get_army();

	if (caster_army == NULL)
		return fail_to_cast_spell(k_text_not_adjacent_to_water, data);

	t_army* boat = find_nearest_owned_boat(*m_map, caster_army->get_owner_number(), army.get_position());

	if (boat == NULL)
		return fail_to_cast_spell(k_text_no_boats_available, data);

	t_adv_map_point point;

	if (!caster_army->find_adjacent_space(point, *boat))
		return fail_to_cast_spell(k_text_not_adjacent_to_water, data);
	pay_cost(army[caster], data);
	play_sound(k_spell_summon_boat);
	boat->teleport(point);
	if (caster_army == m_selected_army)
		reset_pathfinder();
	update();
	return true;
}

VA(0x00507d60, 0x97)
bool t_adventure_frame::ai_cast_summon_boat(t_creature_array& army, t_hero& hero, t_adv_map_point const& point)
{
	t_army* caster_army = army.get_army();
	t_army* boat = find_nearest_owned_boat(*m_map, caster_army->get_owner_number(), point);

	if (boat == NULL)
		return false;

	int cost = hero.get_spell_cost(k_spell_summon_boat);
	int points = hero.get_spell_points() - cost;

	hero.set_spell_points(points);
	boat->teleport(point);
	return true;
}

VA(0x00507e00, 0x3ea)
bool t_adventure_frame::cast_targeted_adventure_spell(t_creature_array& army, int caster, t_spellbook_window_data const& data)
{
	t_creature_stack&    stack = army[caster];
	std::vector<t_hero*> heroes;
	t_spell              spell = translate_spell(data.spell);

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		if (army[i].get_number() <= 0 || army[i].is_dead() || army[i].is_spell_active(spell))
			continue;

		t_hero* hero = army[i].get_hero();

		if (hero != NULL)
			heroes.push_back(hero);
	}
	if (heroes.empty())
		return fail_to_cast_spell(k_text_no_spell_targets, data);

	t_hero* target = NULL;

	if (heroes.size() == 1)
		target = heroes.front();
	else
	{
		t_counted_ptr<t_dialog_adv_spell_target> dialog;

		dialog = new t_dialog_adv_spell_target(this, heroes, data.spell, this);
		if (!dialog->run_modal())
			return false;
		target = dialog->get_target();
	}
	target->set_spell(spell, true);
	pay_cost(stack, data);
	play_sound(spell);
	update();
	return true;
}

DATA_AT(0x00a999c8)
static t_external_string const k_text_cant_cast_in_town("cant_cast_in_town.misc");

VA(0x00508300, 0x1cb)
bool t_adventure_frame::cast_mire(t_creature_array& army, int caster, t_spellbook_window_data const& data, t_town* town)
{
	// Evidence: as in the constructor of t_mire_targeter.
	assert(data.spell == k_spell_mire);
	if (town != NULL)
		return fail_to_cast_spell(k_text_cant_cast_in_town, data);
	m_map_window->set_spell_targeter(new t_mire_targeter(*this, army, caster, data));
	return true;
}

DATA_AT(0x00a999b0)
static t_external_string const k_text_too_many_armies("too_many_armies.spells");

// The army goes to the nearest town, if possible to one without an enemy near it. An army that
// leaves a building becomes an army of its own on the map. The ship of an army at sea is gone.
VA(0x005085e0, 0x7d5)
bool t_adventure_frame::cast_town_gate(t_creature_array& army, int caster, t_spellbook_window_data const& data, t_town* town)
{
	assert(caster >= 0 && caster < t_creature_array::k_size);
	if (town != NULL)
		return fail_to_cast_spell(k_text_cant_cast_in_town, data);

	t_player* player = army.get_owner();

	if (player == NULL)
		return fail_to_cast_spell(k_text_spells_no_town, data);

	t_adv_map_point point;
	bool            is_blocked;
	t_town*         destination
		= find_nearest_town(get_map(), player, army.get_position(), point, &army, NULL, NULL, &is_blocked, true, 0, NULL);

	if (destination == NULL)
	{
		destination = find_nearest_town(get_map(), player, army.get_position(), point, &army, NULL, NULL, &is_blocked, false, 0, NULL);
		if (destination == NULL)
		{
			if (is_blocked)
				return fail_to_cast_spell(k_text_spells_town_blocked, data);
			else
				return fail_to_cast_spell(k_text_spells_no_town, data);
		}
	}

	t_counted_ptr<t_creature_stack> stack = &army[caster];
	t_army*                         moved_army = army.get_army();

	if (moved_army != NULL)
	{
		moved_army->t_adventure_object::move(point);
		moved_army->set_boat_type(k_town_none);
		if (moved_army == m_selected_army)
		{
			m_map->display_selection(moved_army);
			m_map_window->center_view(point);
			reset_pathfinder();
		}
		moved_army->update_state();
	}
	else
	{
		if (player->get_armies()->size() >= t_player::k_max_army_count)
			return fail_to_cast_spell(k_text_too_many_armies, data);

		t_counted_ptr<t_army> new_army = new t_army(&army);

		new_army->set_owner(army.get_owner_number());
		new_army->place(*m_map, point);
		update_army(new_army);
		moved_army = new_army;
	}
	pay_cost(*stack, data);
	play_sound(k_spell_town_gate);
	update();
	if (moved_army != NULL)
	{
		moved_army->visit_town(destination);
		destination->check_bonus_buildings(moved_army, NULL, true);
		moved_army->trigger_events();
	}
	return true;
}

VA(0x00508dc0, 0xf1)
bool t_adventure_frame::cast_pathfinding(t_creature_array& army, int caster, t_spellbook_window_data const& data)
{
	int i;

	// Evidence: as in the constructor of t_mire_targeter.
	assert(data.spell == k_spell_pathfinding);
	for (i = 0; true; i++)
	{
		if (i >= t_creature_array::k_size)
			return fail_to_cast_spell(k_text_no_spell_targets, data);
		if (army[i].get_number() > 0 && !army[i].is_spell_active(k_spell_pathfinding))
			break;
	}
	for (; i < t_creature_array::k_size; i++)
	{
		if (army[i].get_number() > 0)
			army[i].set_spell(k_spell_pathfinding, true);
	}
	pay_cost(army[caster], data);
	play_sound(k_spell_pathfinding);
	if (&army == m_selected_army)
		reset_pathfinder();
	update();
	return true;
}

// Retail bug: whether the spell is active already is not asked, as it is for the other spells. Who
// casts it again on the same day pays for nothing.
bool t_adventure_frame::cast_visions(t_creature_array& army, int caster, t_spellbook_window_data const& data)
{
	assert(caster >= 0 && caster < t_creature_array::k_size);

	t_creature_stack& stack = army[caster];

	stack.set_spell(k_spell_visions, true);
	pay_cost(stack, data);
	play_sound(data.spell);
	update();
	return true;
}

// Dead in retail (never read): the spell of precognition has no other trace.
DATA_AT(0x00a99998)
static t_external_string const k_text_precognition_message("precognition_message.misc");

VA(0x00508fd0, 0x244)
bool t_adventure_frame::cast_adventure_spell(t_creature_array& army, int caster, t_spellbook_window_data const& data,
                                             t_town* town)
{
	if (army[caster].is_dead())
		return false;

	bool result = false;

	switch (data.spell)
	{
	case k_spell_bind_wound:
	case k_spell_heal:
	case k_spell_regeneration:
	case k_spell_simple_healing:
		result = cast_healing(army, caster, data);
		break;
	case k_spell_divine_intervention:
	case k_spell_mass_healing:
		result = cast_mass_healing(army, caster, data);
		break;
	case k_spell_mana:
		result = cast_mana(army, caster, data);
		break;
	case k_spell_freeze:
	case k_spell_health_boost:
	case k_spell_immortality:
	case k_spell_luck:
	case k_spell_morale:
	case k_spell_speed:
	case k_spell_strength:
		result = cast_targeted_adventure_spell(army, caster, data);
		break;
	case k_spell_summon_boat:
		result = cast_summon_boat(army, caster, data);
		break;
	case k_spell_town_gate:
		result = cast_town_gate(army, caster, data, town);
		break;
	case k_spell_mire:
		result = cast_mire(army, caster, data, town);
		break;
	case k_spell_pathfinding:
		result = cast_pathfinding(army, caster, data);
		break;
	case k_spell_visions:
		result = cast_visions(army, caster, data);
		break;
	case k_spell_endurance:
		result = cast_endurance(army, caster, data);
		break;
	}
	if (result && army.get_adventure_object() != NULL)
		army.get_adventure_object()->update_state();
	return result;
}
