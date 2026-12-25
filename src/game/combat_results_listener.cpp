#include "precompiled.h"
#include "combat_results_listener.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "combat_context.h"
#include "creature_array.h"
#include "external_string.h"
#include "network_combat.h"
#include "network_manager.h"
#include "report_combat_results.h"
#include "run_combat.h"
#include "streambuf_operators.h"
#include "va.h"
#include <iostream>

VA(0x00610450, 0x142)
t_combat_results_listener::t_combat_results_listener(t_combat_context& context, unsigned long player_id,
                                                     t_combat_escape_data const& escape_data)
	: m_results_applied(false), m_context(context), m_player_left(false), m_player_id(player_id), m_escape_data(escape_data),
	  m_result(k_combat_result_none)
{
	get_network_manager()->add_message_processor(this);
	m_dialog = new t_basic_dialog(0);
	m_dialog->set_text(k_waiting_for_remote_player, k_justify_center);
	m_dialog->open(false);
}

VA(0x006105a0, 0x173)
t_combat_results_listener::~t_combat_results_listener()
{
	get_network_manager()->remove_message_processor(this);
	if (m_dialog->is_open())
		m_dialog->close(true);
}

VA(0x00610720, 0x5e)
void t_combat_results_listener::wait_for_results()
{
	if (m_dialog->is_open())
		m_dialog->run_modal(false);
	if (m_player_left)
	{
		set_default_results();
		apply_results();
	}
}

// The attacker wins, and all that the defender has is lost.
inline void t_combat_results_listener::set_default_results()
{
	if (m_results_applied)
		return;
	m_result = k_combat_result_defender_defeated;

	t_creature_array& defender = *m_context.get_defender();

	strip_artifacts(defender, m_artifacts);

	t_creature_array* losses = m_context.get_losses();
	t_creature_array& defender_losses = losses[1];

	defender_losses.clear();
	defender.swap_creatures(defender_losses);
}

// Open: exact when the second loop has another condition than the first. `i < sizeof(armies) / sizeof(armies[0])` as in
// town_window, `i != 2` and `i <= 1` all give the game's code. Not in 1.x or in the 2002 build.
// Evidence: is_over is a local. The order of two operands in the last loop needs one to three numbered expressions more or fewer in
// front than `if (map->is_game_over())` gives; of 60 spellings only this one does it and agrees with the Mac version's loops.
VA(0x00610780, 0x15e)
void t_combat_results_listener::apply_results()
{
	if (m_results_applied)
		return;

	t_adventure_map* map = m_context.get_adventure_map();

	m_results_applied = true;

	t_creature_array* losses = m_context.get_losses();
	t_creature_array* armies[2] = { m_context.get_attacker(), m_context.get_defender() };
	t_player*         players[2];
	int               i;

	for (i = 0; i < 2; i++)
		players[i] = armies[i]->get_owner();
	post_process_apply_combat_results(armies, players, losses, m_result, m_context.get_location(), m_context.get_adventure_frame(),
	                                  m_context.get_town());
	run_result_scripts(m_context, losses, m_result);

	bool is_over = map->is_game_over();

	if (is_over)
		return;
	for (i = 0; i < 2; i++)
	{
		for (int j = 0; j < t_creature_array::k_size; j++)
			(*armies[i])[j].clear_temporary_bonuses();
	}
	post_process_apply_combat_surrender(armies, players, losses, m_result, m_context.get_location(),
	                                    m_context.get_adventure_frame(), m_context.get_town(), m_artifacts,
	                                    m_context.keeps_artifacts(), m_context.get_are_real_armies(), m_new_army, m_escape_data);
}

VA(0x006108f0, 0x134)
bool t_combat_results_listener::process_message(t_counted_ptr<t_network_message> message)
{
	switch (message->get_type())
	{
	case k_message_player_left:
		if (get<unsigned long>(*message) == m_player_id)
		{
			m_player_left = true;
			m_dialog->close(true);
		}
		return false;
	case k_message_combat_results:
		m_message = message;
		return true;
	}
	return false;
}

VA(0x00610a30, 0x14d)
void t_combat_results_listener::message_processed()
{
	if (m_message == 0 || m_results_applied)
		return;

	t_counted_ptr<t_network_message> message = m_message;

	m_message = 0;
	try
	{
		if (!receive_combat_results(m_context, *message, m_result, m_artifacts))
			set_default_results();
	}
	catch (std::exception& error)
	{
		set_default_results();
	}
	apply_results();
	m_dialog->close(true);
}
