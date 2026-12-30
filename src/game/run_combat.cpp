#include "precompiled.h"

#include "run_combat.h"

#include "adventure_ai.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "combat_context.h"
#include "combat_escape_data.h"
#include "combat_results_listener.h"
#include "combat_side.h"
#include "combat_window.h"
#include "creature_array.h"
#include "game_application.h"
#include "main_window.h"
#include "network_combat.h"
#include "network_manager.h"
#include "network_message.h"
#include "network_message_processor.h"
#include "options.h"
#include "player.h"
#include "random.h"
#include "report_combat_results.h"
#include "script_context.h"
#include "script_targeting.h"
#include "simulated_combat.h"
#include "streambuf_operators.h"
#include "town.h"
#include "turn_duration_timer.h"

#include "debug_message.h"

namespace
{
	// Waits until another player tells if a combat may be a quick one.
	class t_quick_combat_response_listener : public t_network_message_processor
	{
	public:
		t_quick_combat_response_listener(unsigned long player_id);
		~t_quick_combat_response_listener();

		virtual bool process_message(t_counted_ptr<t_network_message> message);

		bool get_response() const
		{
			return m_response;
		}
		bool is_finished() const
		{
			return m_is_finished;
		}
		bool is_player_gone() const
		{
			return m_is_player_gone;
		}

	private:
		bool          m_response;
		bool          m_is_finished;
		unsigned long m_player_id;
		bool          m_is_player_gone;
	};

	t_quick_combat_response_listener::t_quick_combat_response_listener(unsigned long player_id)
		: m_player_id(player_id)
	{
		get_network_manager()->add_message_processor(this);
		m_response = false;
		m_is_finished = false;
		m_is_player_gone = false;
	}

	VA(0x00809a40, 0x7e)
	t_quick_combat_response_listener::~t_quick_combat_response_listener()
	{
		get_network_manager()->remove_message_processor(this);
	}

	VA(0x00809ac0, 0x160)
	bool t_quick_combat_response_listener::process_message(t_counted_ptr<t_network_message> message)
	{
		try
		{
			switch (message->get_type())
			{
			case k_message_quick_combat_response:
				m_response = get<bool>(*message);
				m_is_finished = true;
				return true;
			case k_message_player_left:
				if (get<unsigned long>(*message) == m_player_id)
				{
					m_is_player_gone = true;
					m_response = false;
					m_is_finished = true;
				}
				return false;
			}
		}
		catch (std::exception& error)
		{
			DEBUG_MESSAGE(error.what());
		}
		return false;
	}
}

// It runs before the booty is shared out. So when a script wins the map here, what the loser
// carried goes to nobody, and not along in a campaign.
VA(0x00809c20, 0x1ce)
void run_result_scripts(t_combat_context& context, t_creature_array const* losses, t_combat_result result)
{
	t_creature_array*      attacker = context.get_attacker();
	t_player*              attacking_player = attacker->get_owner();
	t_creature_array*      defender = context.get_defender();
	t_player*              defending_player = defender->get_owner();
	t_adventure_map*       map = context.get_adventure_map();
	t_adv_map_point const* location = &context.get_location();
	t_adventure_frame*     frame = context.get_adventure_frame(); // Dead in retail (never read)
	t_script_context_hero  attacker_context(map, NULL, attacker, attacking_player, defender, defending_player, location);
	t_script_context_hero  defender_context(map, NULL, defender, defending_player, attacker, attacking_player, location);
	t_map_size             size = map->get_map_size_type();

	if (attacking_player != NULL && attacker_won(result))
	{
		int score = calculate_battle_victory_points(*attacker, *defender, losses[k_combat_side_attacker],
		                                            losses[k_combat_side_defender], size);

		attacking_player->inc_battle_score(score);
	}
	else if (defending_player != NULL && defender_won(result))
	{
		int score = calculate_battle_victory_points(*defender, *attacker, losses[k_combat_side_defender],
		                                            losses[k_combat_side_attacker], size);

		defending_player->inc_battle_score(score);
	}
	execute_hero_script(k_hero_event_lose_combat, attacker_context, losses);
	execute_hero_script(k_hero_event_lose_combat, defender_context, losses);
	if (attacker_won(result))
		execute_hero_script(k_hero_event_win_combat, attacker_context, losses);
	else if (defender_won(result))
		execute_hero_script(k_hero_event_win_combat, defender_context, losses);
}

VA(0x00809df0, 0x28d)
void on_combat_end(t_combat_context& context, t_combat_result result, t_counted_ptr<t_army> new_army)
{
	t_creature_array*  attacker = context.get_attacker();
	t_creature_array*  defender = context.get_defender();
	t_adventure_map*   map = context.get_adventure_map();
	t_adventure_frame* frame = context.get_adventure_frame();

	if (map->is_game_over())
		return;
	attacker->set_in_combat(false);
	defender->set_in_combat(false);
	frame->set_in_combat(false);
	if (!map->is_game_over())
		frame->evaluate_victory_condition();
	if (!map->is_game_over())
		context.on_combat_end(result);
	if (map->is_game_over())
		return;
	t_game_application::set_cursor_visible(context.was_cursor_visible());

	t_counted_ptr<t_army> attacking_army = attacker->get_army();
	t_counted_ptr<t_army> defending_army = defender->get_army();

	if (!map->is_game_over())
	{
		if (attacking_army)
			frame->update_army(attacking_army);
		if (defending_army)
			frame->update_army(defending_army);
		if (new_army)
			frame->update_army(new_army);
		frame->update_armies();
		if (new_army && new_army->get_owner_number() == map->get_local_player_number())
			frame->select_army(new_army);
	}
	if (!map->is_game_over() && attacking_army != NULL)
		attacking_army->trigger_events();
	if (!map->is_game_over() && new_army != NULL)
		new_army->trigger_events();
	if (!map->is_game_over() && defending_army != NULL)
		defending_army->trigger_events();
}

// Retail bug: only a combat that is played asks for the defending player with
// request_player(). After a quick combat of a hot seat game whoever sits there shares out the
// artifacts and chooses the skills.
//
// Evidence: the place of the three calls of use_quick_combat shows the order of the branches that
// ask for it. That each of them sets has_to_ask leaves no trace in the code; but Complete and the
// Chinese edition expand the destructor of the artifact list, which the compiler does only so.
VA(0x0080a080, 0xae0)
void run_combat(t_combat_context& context, bool defender_gives_up, bool is_quick_combat)
{
	t_creature_array*                attacker = context.get_attacker();
	t_player*                        attacking_player = attacker->get_owner();
	t_creature_array*                defender = context.get_defender();
	t_player*                        defending_player = defender->get_owner();
	t_adventure_map*                 map = context.get_adventure_map();
	t_adv_map_point const&           location = context.get_location();
	t_town*                          town = context.get_town();
	t_adventure_frame*               frame = context.get_adventure_frame();
	t_counted_ptr<t_adventure_frame> frame_ptr = frame; // keeps it until the end
	t_counted_ptr<t_army>            new_army;
	t_turn_duration_timer_suspender  timer_suspender(frame->get_turn_duration_timer());
	t_script_context_hero            attacker_context(map, NULL, attacker, attacking_player, defender, defending_player, &location);
	t_script_context_hero            defender_context(map, NULL, defender, defending_player, attacker, attacking_player, &location);

	execute_hero_script(k_hero_event_begin_combat, attacker_context, NULL);
	execute_hero_script(k_hero_event_begin_combat, defender_context, NULL);

	bool is_attacker_human = attacking_player != NULL && !attacking_player->is_computer() && !attacking_player->is_eliminated();
	bool is_defender_human = defending_player != NULL && !defending_player->is_computer() && !defending_player->is_eliminated();
	bool is_defender_remote = is_defender_human && !defending_player->is_local();

	// Evidence: the debug build has an assertion here, whose text is not known: it asks is_local()
	// of a player that may be 0, and its result is no variable.
	assert(attacking_player == NULL || attacking_player->is_local());

	context.set_cursor_visible(t_game_application::is_cursor_visible());

	t_creature_array* armies[k_combat_side_count] = {attacker, defender};
	int               i;

	for (i = 0; i < k_combat_side_count; i++)
		armies[i]->set_in_combat(true);
	frame->set_in_combat(true);

	t_combat_escape_data escape_data;

	escape_data.find_towns(context.get_adventure_map(), armies, context.get_location(), context.get_town(), context.get_garrison());

	int             seed = random();
	t_combat_result result;

	if (defender->empty() || defender_gives_up)
	{
		result = k_combat_result_defender_defeated;

		t_creature_array losses[k_combat_side_count];

		run_result_scripts(context, losses, result);

		t_artifact_list artifacts;
		t_player*       players[k_combat_side_count] = {attacking_player, defending_player};

		if (!context.keeps_artifacts())
			strip_artifacts(*defender, artifacts);
		defender->clear();
		post_process_apply_combat_results(armies, players, context.get_losses(), result, context.get_location(), frame,
		                                  context.get_town());
		post_process_apply_combat_surrender(armies, players, context.get_losses(), result, context.get_location(), frame,
		                                    context.get_town(), artifacts, context.keeps_artifacts(),
		                                    context.get_are_real_armies(), new_army, escape_data);
	}
	else
	{
		if (!is_quick_combat)
		{
			// A combat between computer players is always a quick one. All players who take part
			// have to want it: the one at another computer is asked, and it is a quick one when
			// that player does not answer.
			bool has_to_ask;

			if (!is_attacker_human)
			{
				if (!is_defender_human)
				{
					is_quick_combat = true;
					has_to_ask = false;
				}
				else if (is_defender_remote)
					has_to_ask = true;
				else
				{
					is_quick_combat = use_quick_combat();
					has_to_ask = false;
				}
			}
			else if (!is_defender_human)
			{
				is_quick_combat = use_quick_combat();
				has_to_ask = false;
			}
			else if (is_defender_remote)
				has_to_ask = use_quick_combat();
			else
			{
				is_quick_combat = use_quick_combat();
				has_to_ask = false;
			}
			if (has_to_ask)
			{
				t_counted_ptr<t_network_message> question = new t_network_message(k_message_quick_combat_question);
				t_quick_combat_response_listener listener(defending_player->get_network_id());

				if (!get_network_manager()->send(defending_player->get_network_id(), question))
					is_quick_combat = true;
				else
				{
					while (!listener.is_finished())
						process_message();
					if (listener.is_player_gone())
						is_quick_combat = true;
					else
						is_quick_combat = listener.get_response();
				}
			}
		}
		if (!is_quick_combat && is_defender_remote)
		{
			try
			{
				if (!send_combat_start(defending_player->get_network_id(), context, escape_data, seed, NULL))
					is_quick_combat = true;
			}
			catch (...)
			{
				is_quick_combat = true;
			}
		}
		if (is_quick_combat)
		{
			t_simulated_combat combat(*attacker, attacking_player, attacker->get_magic_dampener_bonus(), *defender,
			                          defending_player, defender->get_magic_dampener_bonus(), *map, location, town, escape_data);

			combat.set_keeps_artifacts(context.keeps_artifacts());
			if (!is_attacker_human && !is_defender_human
			    && ((attacking_player == NULL && defending_player != NULL) || (attacking_player != NULL && defending_player == NULL)))
			{
				// A computer player does more damage to neutral armies the higher
				// the difficulty is.
				float effectiveness = 0.0f;

				switch (map->get_player_difficulty())
				{
				case k_difficulty_novice:
					effectiveness = 1.0f;
					break;
				case k_difficulty_intermediate:
					effectiveness = 1.3f;
					break;
				case k_difficulty_advanced:
					effectiveness = 1.37f;
					break;
				case k_difficulty_expert:
					effectiveness = 1.44f;
					break;
				case k_difficulty_champion:
					effectiveness = 1.5f;
					break;
				}
				if (attacking_player == NULL)
				{
					combat.set_effectiveness(false, 1.0);
					combat.set_effectiveness(true, effectiveness);
				}
				else
				{
					combat.set_effectiveness(true, 1.0);
					combat.set_effectiveness(false, effectiveness);
				}
			}
			combat.run();
			combat.record_results(frame);
			if (is_attacker_human || is_defender_human)
				combat.report_results(frame);

			result = combat.get_result();

			// Evidence: a second array beside the one at the start, in Complete and
			// in the Chinese edition.
			t_creature_array* armies[k_combat_side_count] = {attacker, defender};
			t_player*         players[k_combat_side_count] = {attacking_player, defending_player};

			post_process_apply_combat_results(armies, players, combat.get_losses(), result, context.get_location(), frame,
			                                  context.get_town());
			run_result_scripts(context, combat.get_losses(), result);
			if (!map->is_game_over())
				combat.finalize_combat(frame, context.get_are_real_armies(), new_army);
		}
		else
		{
			if (!is_attacker_human && is_defender_human && !is_defender_remote && &map->get_local_player() != defending_player)
				request_player(*map, defending_player, false);
			if (is_defender_remote && !is_attacker_human)
			{
				t_combat_results_listener listener(context, defending_player->get_network_id(), escape_data);

				listener.wait_for_results();
				result = listener.get_result();
				new_army = listener.get_new_army_ptr();
			}
			else
			{
				t_counted_ptr<t_combat_window> window;

				window = new t_combat_window(&context, NULL, &escape_data, seed);
				window->start();
				window->run_modal();
				result = window->get_result();
				new_army = window->get_new_army_ptr();
			}
		}
	}
	on_combat_end(context, result, new_army);
}

VA(0x0080ab90, 0x13a)
void send_quick_combat_response(t_network_message* question)
{
	try
	{
		t_counted_ptr<t_network_message> response = new t_network_message(k_message_quick_combat_response);

		put(*response, use_quick_combat());
		get_network_manager()->send(question->get_sender_id(), response);
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
	}
}
