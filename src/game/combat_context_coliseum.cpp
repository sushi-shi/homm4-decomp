#include "precompiled.h"
#include "combat_context_coliseum.h"

#include "adv_artifact_pile.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_object_global_id.h"
#include "basic_dialog.h"
#include "combat_result.h"
#include "hero.h"
#include "hero_keyword_replacer.h"
#include "player.h"
#include "report_combat_results.h"
#include "saved_combat.h"
#include "simple_dialog.h"
#include "streambuf_operators.h"

VA(0x005e9a30, 0x9a)
t_combat_context_coliseum::t_combat_context_coliseum()
{
}

// The hero goes into an army of its own, and a copy takes the place in the army of the player until
// the combat ends. Black dragons stand in the front row. Faerie dragons stand behind, and up to two
// of them on their own at the sides.
VA(0x005e9af0, 0x4dc)
t_combat_context_coliseum::t_combat_context_coliseum(t_army* army, t_hero* hero, t_adv_coliseum* coliseum)
{
	m_army = army;
	m_coliseum = coliseum;

	t_player* player = army->get_owner();

	m_defending_army = new t_creature_array_wrapper(coliseum->get_map(), k_no_player_number, k_creature_array_wrapper_movement);
	m_hero_army = new t_creature_array_wrapper(coliseum->get_map(), army->get_owner_number(), k_creature_array_wrapper_movement);
	m_opponent = coliseum->get_opponent(*hero, player != NULL && !player->is_computer());
	if (m_opponent->get_creature_type() == k_creature_faerie_dragon)
	{
		m_defending_army->add(m_opponent->clone(), 3);

		t_creature_stack& stack = (*m_defending_army)[3];

		if (stack.get_number() > 1)
		{
			m_defending_army->add(k_creature_faerie_dragon, 1, 1);
			stack.remove(1);
		}
		if (stack.get_number() > 1)
		{
			m_defending_army->add(k_creature_faerie_dragon, 1, 5);
			stack.remove(1);
		}
	}
	else
		m_defending_army->add(m_opponent->clone(), 4);
	for (m_hero_index = 0; m_hero_index < t_creature_array::k_size; m_hero_index++)
	{
		if (&(*army)[m_hero_index] == hero)
			break;
	}

	t_counted_ptr<t_creature_stack> stack = hero->clone();

	m_army->swap(stack, m_hero_index);
	m_hero_army->swap(stack, m_hero_index);
	m_attacker = m_hero_army;
	m_defender = m_defending_army;
	m_location = army->get_position();
}

VA(0x005e9fd0, 0xdb)
t_combat_context_coliseum::~t_combat_context_coliseum()
{
}

VA(0x005ea0b0, 0x6)
bool const* t_combat_context_coliseum::get_are_real_armies() const
{
	DATA_AT(0x00a5f134)
	static bool k_are_real_armies[] = {true, false};

	return k_are_real_armies;
}

VA(0x005ea0c0, 0x6)
t_combat_context_type t_combat_context_coliseum::get_type() const
{
	return k_combat_context_coliseum;
}

// Evidence: folded with t_combat_object_base::is_permanent. The Mac version has it
// at this place (0x616760).
bool t_combat_context_coliseum::keeps_artifacts() const
{
	return true;
}

VA(0x005ea0d0, 0xe)
bool t_combat_context_coliseum::allows_auto_arrange(bool is_defender) const
{
	return !is_defender;
}

// The hero goes back from the fight into its place in the army. After a win the coliseum counts
// as visited by the hero, who gets as much experience as its present level is long; a player
// is told so, and after a loss sees the text for that. If the army is left with only dead, its
// artifacts go into a pile at its place, one that lies there already or a new one.
VA(0x005ea0e0, 0x7ce)
void t_combat_context_coliseum::on_combat_end(t_combat_result result)
{
	t_counted_ptr<t_creature_stack> stack = new t_creature_stack;

	m_hero_army->swap(stack, m_hero_index);
	m_army->swap(stack, m_hero_index);

	t_hero*                 hero = (*m_army)[m_hero_index].get_hero();
	t_player*               player = m_army->get_owner();
	t_hero_keyword_replacer replacer;

	get_adventure_frame()->update_army(m_army);
	get_adventure_frame()->update_armies();
	if (hero != NULL)
	{
		replacer.add_hero(hero);
		replacer.add_creature(m_opponent->get_number(), m_opponent->get_creature_type(), false);
		if (attacker_won(result))
		{
			hero->set_visited(*m_coliseum, true);

			int experience = hero->add_experience_level();

			if (player != NULL && !player->is_computer())
			{
				t_screen_rect                 rect = t_window::get_main_window()->get_screen_rect();
				t_screen_point                center((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2);
				t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(NULL);

				dialog->set_text(replacer(m_coliseum->get_text("Victory")));
				dialog->add_experience(experience, hero);
				dialog->add_ok_button();
				dialog->open(center);
				dialog->run_modal();
			}
			hero->check_level(*get_adventure_map(), get_adventure_frame(), player);
		}
		else if (player != NULL && !player->is_computer())
			ok_dialog(replacer(m_coliseum->get_text("Loss")));
	}
	if (m_army->is_graveyard())
	{
		t_artifact_list artifacts;

		strip_artifacts(*m_army, artifacts);
		if (!artifacts.empty())
		{
			t_adv_map_point                    point = m_army->get_position();
			t_counted_ptr<t_adv_artifact_pile> pile;

			t_adv_artifact_pile::is_good_creation_point(point, pile, get_adventure_map());
			if (pile == NULL)
			{
				pile = new t_adv_artifact_pile(get_adventure_map()->is_ocean(point));
				pile->place(*get_adventure_map(), point);
			}
			pile->add_artifacts(artifacts, player, NULL);
		}
	}
	get_adventure_map()->post_trigger(m_army, m_coliseum, get_adventure_frame());
}

// Retail bug: m_attacker and m_defender stay 0. t_saved_combat::read gives them to the constructor
// of the battlefield, which asks them for their players: a game that was saved during a combat in
// a coliseum breaks off when it is loaded.
VA(0x005ea8b0, 0x384)
bool t_combat_context_coliseum::read(std::streambuf& stream, t_adventure_map& map, t_saved_combat& saved_combat)
{
	unsigned short version = get<unsigned short>(stream);
	unsigned int   id;

	if (version > 0)
		return false;
	if (!base_read(stream, map, saved_combat))
		return false;
	id = read_adventure_global_id(stream);
	if (!saved_combat.is_remote())
	{
		m_coliseum = dynamic_cast<t_adv_coliseum*>(map.get_object_by_global_id(id));
		if (m_coliseum == NULL)
			return false;
	}
	id = read_adventure_global_id(stream);
	if (!saved_combat.is_remote())
	{
		m_army = dynamic_cast<t_army*>(map.get_object_by_global_id(id));
		if (m_army == NULL)
			return false;
	}
	m_defending_army = new t_creature_array_wrapper(&map, k_no_player_number, k_creature_array_wrapper_movement);
	m_hero_army = new t_creature_array_wrapper(&map, m_army->get_owner_number(), k_creature_array_wrapper_movement);
	if (!m_defending_army->read(stream) || !m_hero_army->read(stream))
		return false;
	m_defending_army->read_postplacement(map);
	m_hero_army->read_postplacement(map);
	m_hero_index = get<unsigned char>(stream);
	m_opponent = new t_creature;
	if (!m_opponent->read(stream))
		return false;
	return true;
}

// Evidence: folded with t_combat_object_base::is_permanent. The Mac version has it
// at this place (0x6159e0).
bool t_combat_context_coliseum::save_allowed() const
{
	return true;
}

VA(0x005eac40, 0x108)
bool t_combat_context_coliseum::write(std::streambuf& stream) const
{
	static unsigned short const k_version = 0;

	put(stream, k_version);
	if (!t_combat_context::write(stream))
		return false;
	write_adventure_global_id(stream, m_coliseum->get_global_id());
	write_adventure_global_id(stream, m_army->get_global_id());
	if (!m_defending_army->write(stream) || !m_hero_army->write(stream))
		return false;
	put<unsigned char>(stream, m_hero_index);
	if (!m_opponent->write(stream))
		return false;
	return true;
}
