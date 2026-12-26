#include "precompiled.h"

// Chosen for the match, not proven: the class is named here, in front of the header that uses it.
class t_script_action_execution_context;

#include "script_set_player_message.h"

#include "adventure_map.h"
#include "player.h"
#include "streambuf_operators.h"

VA(0x00834760, 0xb8)
bool t_script_set_player_message::read_from_map(std::streambuf& stream, int version)
{
	return t_script_player_action::read_from_map(stream, version) && read_string16(stream, m_text);
}

// The files before version 6 have no text.
VA(0x00834820, 0x69)
bool t_script_set_player_message::read(std::streambuf& stream, int version)
{
	if (!t_script_player_action::read(stream, version))
		return false;
	if (version >= 6 && !read_string16(stream, m_text))
		return false;
	return true;
}

// Retail bug: nobody learns that the text could not be written.
VA(0x00834890, 0x8b)
bool t_script_set_player_message::write(std::streambuf& stream) const
{
	if (!t_script_player_action::write(stream))
		return false;
	write_string16(stream, m_text);
	return true;
}

VA(0x00834920, 0x14e)
void t_script_set_loss_condition_text::do_action(t_adventure_map* map, t_player* player,
                                                 t_counted_ptr<t_script_action_execution_context>& execution) const
{
	if (player == 0)
		return;
	map->set_loss_condition_string(player->get_color(), get_text());
}

VA(0x00834a70, 0x14e)
void t_script_set_win_condition_text::do_action(t_adventure_map* map, t_player* player,
                                                t_counted_ptr<t_script_action_execution_context>& execution) const
{
	if (player == 0)
		return;
	map->set_victory_condition_string(player->get_color(), get_text());
}
