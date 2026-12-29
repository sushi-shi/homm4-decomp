// A message from one computer of a network game to another, or from the connection to the game.
//
// Evidence: the layout is that of the constructors (0x007aa290, 0x007aa370).
#ifndef NETWORK_MESSAGE_H
#define NETWORK_MESSAGE_H

#include "counted_object.h"
#include "memory_buffer.h"

// The first six come from the connection.
//
// Evidence: the names are ours. The Mac version has the type: there the constructor of
// t_network_message writes its parameter with put<t_network_message_type>.
enum t_network_message_type
{
	k_message_connected = 0,              // followed by the result
	k_message_disconnected = 1,           // followed by the reason
	k_message_player_joined = 2,          // followed by the number of the player
	k_message_player_left = 3,            // followed by the number of the player and the reason
	k_message_host_found = 4,
	k_message_host_search_finished = 5,   // nobody reads it
	k_message_chat = 6,                   // followed by the text and, once the game has begun, a flag for a whisper
	k_message_map_replaced = 7,           // followed by the size and the map
	k_message_begin_turn = 8,             // followed by the number of the player and the day
	k_message_map_changed = 9,            // followed by who plays now on which computer, the day and the changes of the map
	k_message_game_over = 10,             // followed by whether that is all, the team, and the map or its changes
	k_message_player_retired = 11,        // followed by the number of the player
	k_message_player_eliminated = 12,     // followed by the number of the player
	k_message_setup = 13,                 // followed by what the dialog for the setup shows
	k_message_turn_limit = 14,            // followed by its number in the list
	k_message_position = 15,              // followed by the number of the line, a flag and, only if it is set, the number of the player
	k_message_ready = 16,                 // followed by the number of the line and a flag
	k_message_alignment = 17,             // followed by the number of the line and that of the alignment
	k_message_difficulty = 18,
	k_message_position_request = 19,      // followed by the number of the line and a flag
	k_message_guards_move = 20,           // followed by a flag
	k_message_password_protection = 21,   // followed by a flag
	k_message_begin_game = 22,
	k_message_player_name = 23,           // followed by the name
	k_message_choose_password = 24,       // followed by the color of the player
	k_message_password_chosen = 25,       // followed by the color of the player, a flag and the password if there is one
	k_message_enter_password = 26,        // followed by the color of the player
	k_message_password_entered = 27,      // followed by the color of the player and the password
	k_message_wrong_password = 28,        // followed by the color of the player
	k_message_password_cancelled = 29,    // followed by the color of the player
	k_message_adventure_event = 30,
	k_message_hold_updates = 31,          // followed by whether the updates are held
	k_message_choose_skill = 32,
	k_message_skill_chosen = 33,
	k_message_max_level_reached = 34,
	k_message_new_class = 35,             // followed by the hero
	k_message_learned_spells = 36,        // followed by the hero, the skill and the spells
	k_message_full_army = 37,             // followed by a flag and two groups of creatures
	k_message_army_reduced = 38,          // followed by the two groups after the choice
	k_message_town_lost = 39,             // followed by the name of the town
	k_message_caravans_killed = 40,       // followed by the name of the town, a flag and the heroes
	k_message_player_funds = 41,
	k_message_enemy_charm_result = 42,
	k_message_quick_combat_question = 43,
	k_message_quick_combat_response = 44, // followed by a flag
	k_message_combat_start = 45,
	k_message_combat_results = 46,
	k_message_combat_report = 47,
	k_message_necromancy_results = 48,
	k_message_booty = 49,                 // followed by the creatures and the artifacts
	k_message_booty_distributed = 50,     // followed by the creatures with their artifacts
	k_message_prisoners = 51,             // followed by the names of the heroes and of the town
	k_message_gateway_battle = 52,        // see gateway_base.h
	k_message_action_started = 53,        // followed by its number, and by the random seed if it is not the first and the sender's
	k_message_first_action_received = 54,
	k_message_begin_move = 55,            // followed by the position
	k_message_begin_ranged_attack = 56,   // followed by the target
	k_message_move_to_attack = 57,        // followed by the target, the position and a flag for the way back
	k_message_cast_spell = 58,
	k_message_wait = 59,
	k_message_defend = 60,
	k_message_auto_combat_on = 61,
	k_message_auto_combat_off = 62,
	k_message_retreat = 63,
	k_message_request_surrender = 64,
	k_message_surrender_answer = 65,      // followed by a flag
	k_message_skip_creature_id = 66,
	k_message_no_retreat = 67             // the game has suggested a retreat to the sender, who fights on
};

class t_network_message : public t_counted_object, public t_memory_buffer
{
public:
	t_network_message(void const* data, int size); // one that has arrived
	t_network_message(t_network_message_type type);

	t_network_message_type get_type(); // reads it from the message
	unsigned long          get_sender_id() const; // the number of the computer
	void                   set_sender_id(unsigned long sender_id);

private:
	unsigned long m_sender_id;
}; // SIZE(t_network_message, 0x7c)

#endif
