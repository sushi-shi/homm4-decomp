#include "precompiled.h"

#include "report_combat_results.h"

#include "adv_artifact_pile.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "army.h"
#include "basic_dialog.h"
#include "combat_escape_data.h"
#include "combat_side.h"
#include "creature.h"
#include "creature_array.h"
#include "creature_array_wrapper.h"
#include "creature_traits.h"
#include "dialog_booty.h"
#include "dialog_combat_results.h"
#include "dialog_full_army.h"
#include "dialog_necromancy.h"
#include "enum_operators.h"
#include "external_string.h"
#include "hero.h"
#include "music.h"
#include "network_manager.h"
#include "network_message.h"
#include "player.h"
#include "random_monster_experience.h"
#include "replace_keywords.h"
#include "resurrect_heroes.h"
#include "streambuf_operators.h"
#include "town.h"
#include "town_list.h"

#include "debug_message.h"

// The side of the enemy.
//
// Evidence: the debug map has the name, among the inline functions of this source, and nothing
// else calls it. In front of all functions it stands where the debug build has it.
inline t_combat_side other_side(t_combat_side side)
{
	if (side == k_combat_side_attacker)
		return k_combat_side_defender;
	return k_combat_side_attacker;
}

// Gives the artifacts to a hero who lives, or to any hero, or to anybody who can carry them.
VA(0x007fb560, 0x1bf)
void auto_distribute_booty(t_creature_array& creatures, t_artifact_list& artifacts)
{
	if (artifacts.empty())
		return;

	t_creature_stack* taker = NULL;
	int               i;

	i = 0;
	while (i < t_creature_array::k_size && taker == NULL)
	{
		if (creatures[i].get_hero() != NULL && !creatures[i].get_hero()->is_dead())
			taker = &creatures[i];
		else
			i++;
	}
	i = 0;
	while (i < t_creature_array::k_size && taker == NULL)
	{
		if (creatures[i].get_hero() != NULL)
			taker = &creatures[i];
		else
			i++;
	}
	i = 0;
	while (i < t_creature_array::k_size && taker == NULL)
	{
		if (dynamic_cast<t_stack_with_backpack*>(&creatures[i]) != NULL)
			taker = &creatures[i];
		else
			i++;
	}
	if (taker == NULL)
		return;
	i = 0;
	while (i < artifacts.size())
	{
		taker->add(artifacts[i], true);
		i++;
	}
	artifacts.clear();
}

DATA_AT(0x00ac19e0)
t_external_string const k_text_booty_title("post_combat_booty_title");
DATA_AT(0x00ac19c8)
t_external_string const k_text_booty_singular("post_combat_booty_text_singular");
DATA_AT(0x00ac19b0)
t_external_string const k_text_booty_plural("post_combat_booty_text_plural");

// Brings a part of the living creatures back that the army has lost.
VA(0x007fba50, 0xf2)
t_hero* do_resurrection(t_creature_array& army, t_creature_array const& losses, t_creature_array& resurrected, bool add_to_army)
{
	t_hero* hero = army.get_most_powerful_skill(k_skill_resurrection);

	if (hero == NULL)
		return NULL;

	int percentage = hero->get_skill_power(k_skill_resurrection);
	int i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (losses[i].get_creature() == NULL)
			continue;
		if (losses[i].has_ability(k_ability_undead) || losses[i].has_ability(k_ability_mechanical)
		    || losses[i].has_ability(k_ability_elemental))
			continue;

		int count = losses[i].get_number() * percentage / 100;

		if (count < 1)
			continue;
		resurrected.add(losses[i].get_creature_type(), count);
		if (add_to_army)
			army.add(losses[i].get_creature_type(), count);
	}
	return hero;
}

// The experience that a hero of the first level raises, by mastery, from none on.
//
// Evidence: the code reads from the second number on, 0x0099039c.
DATA_AT(0x00990398)
static int const k_necromancy_limits[] = {40, 40, 80, 120, 160, 200};

DATA_AT(0x00a78bf8)
static t_creature_type k_necromancy_creatures[] = {k_creature_skeleton, k_creature_skeleton, k_creature_skeleton,
                                                   k_creature_ghost,    k_creature_ghost,    k_creature_vampire};

// Raises undead from the creatures that the enemy has lost. The hero who did it is
// stored even if nobody rises.
//
// The skill turns a part of the experience that the dead were worth into undead, up to a limit that
// grows by a tenth with each level: with basic Necromancy a hero of level 6 raises undead worth at
// most 40 + 40 * 5 / 10 = 60. They are of the best kind that the mastery allows and one of which
// the experience pays for, and never more than creatures have died.
VA(0x007fbb50, 0x1dc)
void do_necromancy(t_creature_array& army, t_player* player, t_creature_array const& losses, t_hero** hero,
                   t_creature_array& raised)
{
	int experience = 0;
	int number = 0;

	*hero = army.get_most_powerful_skill(k_skill_necromancy);
	if (*hero == NULL)
		return;

	t_skill_mastery mastery = (*hero)->get_skill(k_skill_necromancy);
	int             percentage = (*hero)->get_skill_power(k_skill_necromancy);
	int             limit = k_necromancy_limits[mastery + 1];
	int             i;

	limit += limit * ((*hero)->get_level() - 1) / 10;
	if (player != NULL)
		percentage += player->get_necromancy_amplifier_bonus();
	if (army.get_grail_data().gets_global_grail_effects(k_town_death))
	{
		limit += limit / 2;
		percentage += 10;
	}
	if (percentage > 100)
		percentage = 100;
	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature const* creature = losses[i].get_creature();

		if (creature == NULL)
			continue;
		if (creature->has_ability(k_ability_undead) || creature->has_ability(k_ability_mechanical)
		    || creature->has_ability(k_ability_elemental))
			continue;

		int value = creature->get_experience_value(k_whole_stack) * percentage / 100;

		if (value < 1)
			continue;
		number += creature->get_number();
		experience += value;
	}
	if (experience > limit)
		experience = limit;
	if (experience <= 0)
		return;
	for (i = mastery + 1; i >= 0; i--)
	{
		if (get_traits(k_necromancy_creatures[i]).experience <= experience)
			break;
	}
	if (i < 0)
		return;

	t_creature_type type = k_necromancy_creatures[i];
	int             creature_experience = get_traits(type).experience;
	int             count = (experience + creature_experience / 2) / creature_experience;

	if (count > number)
		count = number;
	if (count <= 0)
		return;
	raised.add(type, count);
}

DATA_AT(0x00ac1998)
static t_external_string const k_text_prisoner("combat_results_prisoner.misc");

VA(0x007fbe40, 0x1e8)
void show_prisoner_message(std::string const& heroes, std::string const& town)
{
	t_counted_ptr<t_basic_dialog> dialog;
	std::string                   message;

	message = replace_keywords(k_text_prisoner, "%heroes", heroes, "%town", town);
	dialog = new t_basic_dialog(NULL);
	dialog->set_text(message);
	dialog->add_ok_button();
	dialog->open();
	dialog->run_modal();
}

// Retail bug: a message that ends too early throws, and the dialog then opens
// with what has arrived.
VA(0x007fc030, 0x171)
void receive_prisoner_message(t_adventure_frame* frame, t_network_message* message)
{
	std::string heroes;
	std::string town;

	try
	{
		if (!read_string16(*message, heroes) || !read_string16(*message, town))
			return;
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
	}
	show_prisoner_message(heroes, town);
}

VA(0x007fc1f0, 0x241)
static void strip_of_artifacts(t_creature_stack* stack, t_artifact_list& artifacts)
{
	while (stack->get_backpack_count() != 0)
		artifacts.push_back(stack->remove_backpack(0));

	t_hero*         hero = stack->get_hero();
	t_artifact_slot slot;

	if (hero != NULL)
	{
		for (slot = k_artifact_slot_bow; slot < k_artifact_slot_hero_count; enum_incr(slot))
		{
			t_artifact artifact = hero->remove(slot);

			if (artifact.get_icon() != k_artifact_none)
				artifacts.push_back(artifact);
		}
	}
}

VA(0x007fc1b0, 0x38)
void strip_artifacts(t_creature_array& army, t_artifact_list& artifacts)
{
	int i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack& stack = army[i];

		if (stack.get_number() == 0)
			continue;
		strip_of_artifacts(&stack, artifacts);
	}
}

VA(0x007fc4a0, 0x109)
static void show_combat_results(t_creature_array** armies, bool is_defender, t_creature_array* losses, t_combat_result result,
                                t_window* window, bool in_town, t_counted_ptr<t_creature_stack> (&leaders)[k_combat_side_count],
                                t_combat_escape_data const& escape_data)
{
	t_counted_ptr<t_combat_results_dialog> dialog;
	t_sound_cache                          music = get_music_playing();

	stop_music();
	dialog = new t_combat_results_dialog(window, armies, is_defender, losses, result, in_town, leaders, escape_data);
	dialog->run_modal();
	play_music(music);
}

VA(0x007fc440, 0x54)
void report_combat_results(t_creature_array** armies, t_player** players, t_creature_array* losses, t_combat_result result,
                           t_window* window, bool in_town, t_counted_ptr<t_creature_stack> (&leaders)[k_combat_side_count],
                           t_combat_escape_data const& escape_data)
{
	show_combat_results(armies,
	                    players[k_combat_side_attacker] == NULL || !players[k_combat_side_attacker]->is_local()
	                        || players[k_combat_side_attacker]->is_computer(),
	                    losses, result, window, in_town, leaders, escape_data);
}

VA(0x007fc5b0, 0x317)
void send_combat_report(t_creature_array** armies, int const* player_numbers, t_creature_array const* losses,
                        t_combat_result result, t_town const* town,
                        t_counted_ptr<t_creature_stack> (&leaders)[k_combat_side_count], t_combat_escape_data const& escape_data)
{
	try
	{
		t_counted_ptr<t_network_message> message_ptr = new t_network_message(k_message_combat_report);
		t_network_message*               message = message_ptr;
		int                              i;

		for (i = 0; i < k_combat_side_count; i++)
		{
			put<signed char>(*message, player_numbers[i]);

			t_creature_array leader;

			leader.add(leaders[i], 0);
			if (!armies[i]->write(*message) || !losses[i].write(*message) || !leader.write(*message))
				return;
		}
		put<signed char>(*message, result);
		put<bool>(*message, town != NULL);
		if (!escape_data.write(*message))
			return;

		t_adventure_map* map = armies[k_combat_side_attacker]->get_map();

		if (map == NULL)
			map = armies[k_combat_side_defender]->get_map();

		t_player& receiver = map->get_player(player_numbers[k_combat_side_defender]);

		if (!get_network_manager()->send(receiver.get_network_id(), message))
			return;
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
	}
}

VA(0x007fc8d0, 0x3c8)
void receive_combat_report(t_adventure_frame* frame, t_adventure_map* map, std::streambuf& stream)
{
	try
	{
		t_counted_ptr<t_creature_array_wrapper> army_ptrs[k_combat_side_count];
		t_creature_array                        losses[k_combat_side_count];
		t_counted_ptr<t_creature_stack>         leaders[k_combat_side_count];
		t_combat_escape_data                    escape_data;
		t_creature_array*                       armies[k_combat_side_count];
		int                                     i;

		for (i = 0; i < k_combat_side_count; i++)
		{
			int player_number = get<signed char>(stream);

			army_ptrs[i] = new t_creature_array_wrapper(map, player_number, k_creature_array_wrapper_movement);
			armies[i] = army_ptrs[i];

			t_creature_array leader;

			if (!army_ptrs[i]->read(stream) || !losses[i].read(stream) || !leader.read(stream))
				return;
			leaders[i] = &leader[0];
		}

		t_combat_result result = static_cast<t_combat_result>(get<signed char>(stream));
		bool            in_town = get<bool>(stream);

		if (!escape_data.read(stream))
			return;
		show_combat_results(armies, true, losses, result, frame, in_town, leaders, escape_data);
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
	}
}

DATA_AT(0x00ac1980)
static t_external_string const k_text_retreat("resurrect_heroes_post_retreat.misc");

// The creatures are gone, and the heroes are dead.
static void kill_heroes(t_creature_array& army)
{
	int i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = army[i].get_hero();

		if (hero != NULL)
			hero->set_dead(true);
		else
		{
			t_creature* creature = army[i].get_creature();

			if (creature != NULL)
				army.clear(i);
		}
	}
}

// Kills the heroes of an army that lost everything. The heroes of an army that flees to a
// town come back to life, and if the combat was in a town those of the winner too, or of
// the defender if both lost.
//
// Evidence: the debug map has enum_incr of the sides first in this unit.
VA(0x007fcdb0, 0x780)
void post_process_combat_results(t_creature_array** armies, t_player** players, t_creature_array* losses, t_combat_result result,
                                 t_window* window, t_town const* town, t_combat_escape_data const& escape_data)
{
	switch (result)
	{
	case k_combat_result_defender_defeated:
		kill_heroes(*armies[k_combat_side_defender]);
		break;
	case k_combat_result_attacker_defeated:
		kill_heroes(*armies[k_combat_side_attacker]);
		break;
	case k_combat_result_both_lost:
		kill_heroes(*armies[k_combat_side_attacker]);
		kill_heroes(*armies[k_combat_side_defender]);
		break;
	}

	std::string texts[k_combat_side_count];
	bool        resurrects[k_combat_side_count];

	memset(resurrects, 0, sizeof(resurrects));

	if (town != NULL)
	{
		if (attacker_won(result))
		{
			resurrects[k_combat_side_attacker] = true;
			texts[k_combat_side_attacker] = k_text_resurrect_heroes;
		}
		else
		{
			resurrects[k_combat_side_defender] = true;
			texts[k_combat_side_defender] = k_text_resurrect_heroes;
		}
	}
	switch (result)
	{
	case k_combat_result_attacker_retreated:
		resurrects[k_combat_side_attacker] = true;
		texts[k_combat_side_attacker]
			= replace_keywords(k_text_retreat, "%town", escape_data.get_town_name(k_town_for_retreat + k_combat_side_attacker));
		break;
	case k_combat_result_attacker_surrendered:
		resurrects[k_combat_side_attacker] = true;
		texts[k_combat_side_attacker]
			= replace_keywords(k_text_retreat, "%town", escape_data.get_town_name(k_town_for_surrender + k_combat_side_attacker));
		break;
	case k_combat_result_attacker_used_town_gate:
		resurrects[k_combat_side_attacker] = true;
		texts[k_combat_side_attacker]
			= replace_keywords(k_text_retreat, "%town", escape_data.get_town_name(k_town_for_gate + k_combat_side_attacker));
		break;
	case k_combat_result_defender_retreated:
		resurrects[k_combat_side_defender] = true;
		texts[k_combat_side_defender]
			= replace_keywords(k_text_retreat, "%town", escape_data.get_town_name(k_town_for_retreat + k_combat_side_defender));
		break;
	case k_combat_result_defender_surrendered:
		resurrects[k_combat_side_defender] = true;
		texts[k_combat_side_defender]
			= replace_keywords(k_text_retreat, "%town", escape_data.get_town_name(k_town_for_surrender + k_combat_side_defender));
		break;
	case k_combat_result_defender_used_town_gate:
		resurrects[k_combat_side_defender] = true;
		texts[k_combat_side_defender]
			= replace_keywords(k_text_retreat, "%town", escape_data.get_town_name(k_town_for_gate + k_combat_side_defender));
		break;
	}
	for (t_combat_side side = k_combat_side_attacker; side < k_combat_side_count; enum_incr(side))
	{
		if (resurrects[side])
		{
			resurrect_heroes(*armies[side], texts[side], window);
			for (int i = 0; i < t_creature_array::k_size; i++)
			{
				if (losses[side][i].get_hero() != NULL)
					losses[side].clear(i);
			}
		}
	}
}

// Gives the artifacts to the winner, or leaves them on the map when nobody is there to take them.
static void distribute_booty(t_window* window, t_creature_array* winner, t_player* winner_player, t_creature_array* loser,
                             t_player* loser_player, bool is_real_army, t_adv_map_point location,
                             t_adv_map_point army_location, t_artifact_list& artifacts, t_adventure_map* map)
{
	if (artifacts.empty())
		return;
	if (winner != NULL && is_real_army)
	{
		if (winner_player != NULL && !winner_player->is_computer())
		{
			if (winner_player->is_local())
			{
				std::string text;

				if (artifacts.size() == 1)
					text = k_text_booty_singular;
				else
					text = k_text_booty_plural;

				t_counted_ptr<t_dialog_booty> dialog = new t_dialog_booty(window, map->get_map_window()->get_frame(), *winner,
				                                                          artifacts, k_text_booty_title, text);

				dialog->run_modal();
			}
			else if (!send_booty(winner_player, *winner, artifacts, map->get_map_window()->get_frame()))
				auto_distribute_booty(*winner, artifacts);
		}
		else
			auto_distribute_booty(*winner, artifacts);
	}
	else
	{
		t_counted_ptr<t_adv_artifact_pile> pile;
		t_adv_map_point                    point;

		if (location == army_location)
		{
			point = location;
			t_adv_artifact_pile::is_good_creation_point(point, pile, map);
		}
		else if (t_adv_artifact_pile::is_good_creation_point(location, pile, map))
			point = location;
		else if (t_adv_artifact_pile::is_good_creation_point(army_location, pile, map))
			point = army_location;
		else
			point = location;
		if (pile == NULL)
		{
			pile = new t_adv_artifact_pile(map->is_ocean(point));
			pile->place(*map, point);
		}
		pile->add_artifacts(artifacts, winner_player, loser_player);
	}
}

VA(0x007fe3b0, 0x207)
static void send_prisoner_message(t_player* player, std::string const& heroes, std::string const& town)
{
	t_counted_ptr<t_network_message> message = new t_network_message(k_message_prisoners);

	try
	{
		if (!write_string16(*message, heroes) || !write_string16(*message, town))
			return;
		if (!get_network_manager()->send(player->get_network_id(), message))
			return;
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
	}
}

// The heroes of the loser come back to life as prisoners, in the town of the combat or in the
// town of the winner that is nearest to it. The level does not count there: a town below the ground
// is as near as if it lay above. Without a town of the winner nobody becomes a prisoner, and the
// heroes are gone. An army without a living hero does not take the
// town of the combat (t_town::captured), so that one does not count then. The heroes of
// neutral creatures are gone.
VA(0x007fde50, 0x553)
static void check_for_prisoners(t_creature_array& winner, t_player* winner_player, t_creature_array& loser,
                                t_player* loser_player, t_adv_map_point const& location, t_town* town,
                                t_artifact_list& artifacts, bool keeps_artifacts)
{
	int     i;
	t_hero* hero;

	if (!keeps_artifacts)
	{
		for (i = 0; i < t_creature_array::k_size; i++)
		{
			t_stack_with_backpack* stack = dynamic_cast<t_stack_with_backpack*>(&loser[i]);

			if (stack != NULL)
				strip_of_artifacts(stack, artifacts);
		}
	}
	if (loser_player == NULL)
	{
		for (i = 0; i < t_creature_array::k_size; i++)
		{
			hero = loser[i].get_hero();

			if (hero != NULL)
				loser.clear(i);
		}
		return;
	}
	if (town != NULL && winner.get_living_hero_count() == 0 && town->get_owner_number() != winner.get_owner_number())
		town = NULL;
	if (town == NULL)
	{
		if (winner_player == NULL)
			return;

		t_town_list* towns = winner_player->get_towns();

		if (towns->size() == 0)
			return;

		double nearest_distance = 99999999.0;
		int    nearest = 0;

		for (i = 0; i < towns->size(); i++)
		{
			double town_distance = distance(location - (*towns)[i]->get_position());

			if (town_distance <= nearest_distance)
			{
				nearest_distance = town_distance;
				nearest = i;
			}
		}
		town = (*towns)[nearest];
	}

	t_adventure_map* map = town->get_map();
	t_player_color   color = loser_player->get_color();
	int              player_number = map->get_player_number(color);
	std::string      heroes;
	bool             is_first = true;
	bool             has_prisoners = false;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		hero = loser[i].get_hero();

		if (hero == NULL)
			continue;
		has_prisoners = true;
		hero->set_dead(false);
		hero->set_wounds(0);

		t_town_prisoner prisoner;

		prisoner.hero = hero;
		prisoner.player_number = player_number;
		town->add_prisoner(&prisoner);
		if (!is_first)
			heroes = heroes + ", ";
		heroes = heroes + hero->get_name(false);
		loser.clear(i);
		is_first = false;
	}
	if (!has_prisoners)
		return;
	town->update_state();

	bool is_winner_human = winner_player != NULL && !winner_player->is_computer();
	bool is_loser_human = !loser_player->is_computer();

	if ((is_winner_human && winner_player->is_local()) || (is_loser_human && loser_player->is_local()))
		show_prisoner_message(heroes, town->get_name());
	if (is_winner_human && !winner_player->is_local())
		send_prisoner_message(winner_player, heroes, town->get_name());
	if (is_loser_human && !loser_player->is_local())
		send_prisoner_message(loser_player, heroes, town->get_name());
}

static void grab_artifacts(t_creature_array** armies, t_artifact_list& artifacts)
{
	strip_artifacts(*armies[k_combat_side_attacker], artifacts);
	strip_artifacts(*armies[k_combat_side_defender], artifacts);
}

// Puts what is left of the army at its town. Which town that is was settled before the combat
// (t_combat_escape_data::find_towns).
VA(0x007fe5c0, 0x13e)
static void transfer_army_to_nearest_town(t_adventure_map* map, t_creature_array* army, t_player* player,
                                          t_adv_map_point const& point, unsigned int const& town_id,
                                          t_counted_ptr<t_army>& new_army)
{
	assert(army != NULL);
	if (player == NULL || army->empty())
		return;

	t_adventure_object* object = map->get_adventure_object_with_gid(town_id);
	t_town*             town = dynamic_cast<t_town*>(object);

	new_army = new t_army(army);

	t_player_color color = player->get_color();
	int            player_number = map->get_player_number(color);

	new_army->set_owner(player_number);
	new_army->place(*map, point);
	if (town != NULL)
	{
		new_army->visit_town(town);
		town->check_bonus_buildings(new_army, NULL, true);
	}
}

// Only the heroes get away, all but dead, and with no more than 3.1 points of movement (the game
// counts in hundredths).
VA(0x007fe700, 0x8d)
static void retreat_army(t_adventure_map* map, t_creature_array& army, t_player* player, t_adv_map_point const& point,
                         unsigned int const& town_id, t_counted_ptr<t_army>& new_army)
{
	int i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = army[i].get_hero();

		if (hero == NULL)
		{
			t_creature* creature = army[i].get_creature();

			if (creature != NULL)
				army.clear(i);
		}
		else if (!hero->is_dead())
			hero->set_wounds(hero->get_hit_points() - 1);
	}
	army.expend_most_movement(310);
	transfer_army_to_nearest_town(map, &army, player, point, town_id, new_army);
}

// An army that has paid keeps all that it has, and so does one that leaves by Town Gate, which
// costs nothing.
//
// Evidence: the executable has no such function; the debug build has it, with a bool that nothing
// in it reads. Its four calls in post_process_apply_combat_surrender take their arguments as those
// of an inline function are taken, other than the two calls of retreat_army there. With the bool it
// would cost the inliner one more than what is free, and ~t_artifact would be called at the end of
// that function, which it is not.
static void surrender_army(t_adventure_map* map, t_creature_array& army, t_player* player, t_adv_map_point const& point,
                           unsigned int const& town_id, t_counted_ptr<t_army>& new_army)
{
	transfer_army_to_nearest_town(map, &army, player, point, town_id, new_army);
}

// Brings the army that got away to its town, takes the prisoners, and shares out the artifacts.
VA(0x007fd530, 0x918)
void post_process_apply_combat_surrender(t_creature_array** armies, t_player** players, t_creature_array* losses,
                                         t_combat_result result, t_adv_map_point const& location, t_window* window, t_town* town,
                                         t_artifact_list artifacts, bool keeps_artifacts, bool const* are_real_armies,
                                         t_counted_ptr<t_army>& new_army, t_combat_escape_data const& escape_data)
{
	t_adventure_map* map = armies[k_combat_side_attacker]->get_map();
	t_combat_side    winner;

	if (map == NULL)
		map = armies[k_combat_side_defender]->get_map();
	new_army = NULL;
	if (attacker_won(result))
		winner = k_combat_side_attacker;
	else if (defender_won(result))
		winner = k_combat_side_defender;
	else
		winner = k_combat_side_count;

	t_adv_map_point army_location = location;

	if (armies[k_combat_side_attacker]->get_position() != army_location)
		army_location = armies[k_combat_side_attacker]->get_position();
	else if (armies[k_combat_side_defender]->get_position() != army_location)
		army_location = armies[k_combat_side_defender]->get_position();

	t_adv_map_point point;
	unsigned int    town_id;

	switch (result)
	{
	case k_combat_result_attacker_retreated:
		point = escape_data.get_position(k_town_for_retreat + k_combat_side_attacker);
		town_id = escape_data.town_ids[k_town_for_retreat + k_combat_side_attacker];
		retreat_army(map, *armies[k_combat_side_attacker], players[k_combat_side_attacker], point, town_id, new_army);
		assert(artifacts.empty());
		break;
	case k_combat_result_defender_retreated:
		point = escape_data.get_position(k_town_for_retreat + k_combat_side_defender);
		town_id = escape_data.town_ids[k_town_for_retreat + k_combat_side_defender];
		retreat_army(map, *armies[k_combat_side_defender], players[k_combat_side_defender], point, town_id, new_army);
		assert(artifacts.empty());
		break;
	case k_combat_result_attacker_surrendered:
		point = escape_data.get_position(k_town_for_surrender + k_combat_side_attacker);
		town_id = escape_data.town_ids[k_town_for_surrender + k_combat_side_attacker];
		surrender_army(map, *armies[k_combat_side_attacker], players[k_combat_side_attacker], point, town_id, new_army);
		assert(artifacts.empty());
		break;
	case k_combat_result_defender_surrendered:
		point = escape_data.get_position(k_town_for_surrender + k_combat_side_defender);
		town_id = escape_data.town_ids[k_town_for_surrender + k_combat_side_defender];
		surrender_army(map, *armies[k_combat_side_defender], players[k_combat_side_defender], point, town_id, new_army);
		assert(artifacts.empty());
		break;
	case k_combat_result_attacker_used_town_gate:
		point = escape_data.get_position(k_town_for_gate + k_combat_side_attacker);
		town_id = escape_data.town_ids[k_town_for_gate + k_combat_side_attacker];
		surrender_army(map, *armies[k_combat_side_attacker], players[k_combat_side_attacker], point, town_id, new_army);
		assert(artifacts.empty());
		break;
	case k_combat_result_defender_used_town_gate:
		point = escape_data.get_position(k_town_for_gate + k_combat_side_defender);
		town_id = escape_data.town_ids[k_town_for_gate + k_combat_side_defender];
		surrender_army(map, *armies[k_combat_side_defender], players[k_combat_side_defender], point, town_id, new_army);
		assert(artifacts.empty());
		break;
	case k_combat_result_attacker_defeated:
		check_for_prisoners(*armies[k_combat_side_defender], players[k_combat_side_defender], *armies[k_combat_side_attacker],
		                    players[k_combat_side_attacker], location, town, artifacts, keeps_artifacts);
		break;
	case k_combat_result_defender_defeated:
		check_for_prisoners(*armies[k_combat_side_attacker], players[k_combat_side_attacker], *armies[k_combat_side_defender],
		                    players[k_combat_side_defender], location, town, artifacts, keeps_artifacts);
		break;
	case k_combat_result_both_lost:
		if (!keeps_artifacts)
			grab_artifacts(armies, artifacts);
		break;
	default:
		assert(false);
		return;
	}

	t_creature_array* winner_army;
	t_player*         winner_player;
	t_creature_array* loser_army; // Dead in retail (never read): distribute_booty takes it and does not look at it
	t_player*         loser_player;
	bool              is_real_army;

	if (winner == k_combat_side_count)
	{
		winner_army = NULL;
		winner_player = players[k_combat_side_attacker];
		loser_army = NULL;
		loser_player = players[k_combat_side_defender];
		is_real_army = false;
	}
	else
	{
		winner_army = armies[winner];
		winner_player = players[winner];
		loser_army = armies[other_side(winner)];
		loser_player = players[other_side(winner)];
		is_real_army = are_real_armies[winner];
	}
	if (!keeps_artifacts)
		distribute_booty(window, winner_army, winner_player, loser_army, loser_player, is_real_army, location, army_location,
		                 artifacts, map);
}

// The winner resurrects, raises undead and learns from the combat. For a human player the
// experience is divided by the factor of the difficulty.
VA(0x007fe8a0, 0x2d9)
static void post_combat_victor(t_creature_array& army, t_player* player, t_creature_array const& losses,
                               t_creature_array const& enemy_losses, t_town* town, t_adventure_frame* frame)
{
	int              experience = enemy_losses.get_experience_value();
	t_creature_array resurrected;
	t_creature_array undead;
	t_hero*          necromancer = NULL;
	t_hero*          healer = NULL;
	t_army*          visitor = NULL;

	healer = do_resurrection(army, losses, resurrected, true);
	do_necromancy(army, player, enemy_losses, &necromancer, undead);
	if (frame != NULL && player != NULL && !player->is_computer())
	{
		if (!resurrected.empty() || !undead.empty())
		{
			if (player->is_local())
			{
				t_counted_ptr<t_dialog_necromancy> dialog;

				dialog = new t_dialog_necromancy(frame);
				if (!resurrected.empty())
					dialog->set_resurrection(healer, resurrected);
				if (!undead.empty())
					dialog->set_necromancy(necromancer, &undead[0]);
				dialog->open();
				dialog->run_modal();
			}
			else
				send_necromancy_results(player, healer, resurrected, necromancer, undead);
			merge(army, undead);
			if (!undead.empty())
				run_full_army_dialog(player, frame, army, undead);
		}
	}
	else
		merge(army, undead);
	if (player != NULL && !player->is_computer())
	{
		t_adventure_map* map = army.get_map();

		experience = experience / get_monster_difficulty(map->get_player_difficulty()) + 0.5;
	}
	army.add_experience(experience, frame, false);
	if (town != NULL)
	{
		army.visit_town(town);
		visitor = army.get_army();

		bool is_garrison = &town->get_garrison() == &army;

		town->check_bonus_buildings(visitor, NULL, is_garrison);
	}
}

VA(0x007fe790, 0x107)
void post_process_apply_combat_results(t_creature_array** armies, t_player** players, t_creature_array const* losses,
                                       t_combat_result result, t_adv_map_point const& location, t_adventure_frame* frame,
                                       t_town* town)
{
	t_adventure_map* map = armies[k_combat_side_attacker]->get_map();
	int              i;

	if (map == NULL)
		map = armies[k_combat_side_defender]->get_map();

	t_hero* hero = NULL;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (players[k_combat_side_defender] == NULL && defender_lost(result))
		{
			hero = (*armies[k_combat_side_defender])[i].get_hero();
			if (hero != NULL)
				map->add_defeated_hero(hero);
		}
		if (players[k_combat_side_attacker] == NULL && attacker_lost(result))
		{
			hero = (*armies[k_combat_side_attacker])[i].get_hero();
			if (hero != NULL)
				map->add_defeated_hero(hero);
		}
	}
	if (attacker_won(result))
		post_combat_victor(*armies[k_combat_side_attacker], players[k_combat_side_attacker], losses[k_combat_side_attacker],
		                   losses[k_combat_side_defender], town, frame);
	else if (defender_won(result))
		post_combat_victor(*armies[k_combat_side_defender], players[k_combat_side_defender], losses[k_combat_side_defender],
		                   losses[k_combat_side_attacker], town, frame);
}

