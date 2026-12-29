#include "precompiled.h"

#include "gateway_base.h"

#include "adv_object_strings.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "adventure_path_finder.h"
#include "adventure_sounds.h"
#include "angle.h"
#include "army.h"
#include "external_string.h"
#include "main_window.h"
#include "network_manager.h"
#include "network_message.h"
#include "player.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"
#include "town.h"

#include "debug_message.h"

namespace
{
	int const k_map_version = 1;
}

std::string t_gateway_base::get_balloon_help() const
{
	if (m_identifier.empty())
		return t_stationary_adventure_object::get_balloon_help();
	return replace_keywords(k_named_object_balloon_help, "%name", m_identifier, "%type", get_text("name"));
}

VA(0x00723280, 0x141)
std::string t_gateway_base::get_name() const
{
	if (m_identifier.empty())
		return t_stationary_adventure_object::get_name();
	return m_identifier;
}

int t_gateway_base::get_version() const
{
	return 1;
}

VA(0x007233d0, 0x190)
void t_gateway_base::initialize(t_adventure_map& map)
{
	t_stationary_adventure_object::initialize(map);
	if (m_identifier.empty())
		m_identifier = map.get_random_name(get_model_type());
}

VA(0x00723560, 0x29)
bool t_gateway_base::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	return version < 1 || read_string16(stream, m_identifier);
}

bool t_gateway_base::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_version)
		return false;
	return version < 1 || read_string16(stream, m_identifier);
}

VA(0x00723590, 0x62)
bool t_gateway_base::write(std::streambuf& stream) const
{
	return write_string16(stream, m_identifier);
}

VA(0x00723600, 0x211)
void t_gateway_base::send_battle_message(t_army const* army, std::string const& name) const
{
	try
	{
		t_counted_ptr<t_network_message> message = new t_network_message(k_message_gateway_battle);

		if (!::write(*message, get_type()) || !write_string16(*message, name))
			return;
		put<t_adv_map_point>(*message, army->get_position());
		get_network_manager()->send(army->get_owner()->get_network_id(), message);
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
	}
}

VA(0x00723820, 0x3c8)
void receive_gateway_battle(t_adventure_frame* frame, t_network_message* message)
{
	t_qualified_adv_object_type type;
	std::string                 name;
	t_adv_map_point             point;

	if (!::read(*message, type) || !read_string16(*message, name))
		return;
	point = get<t_adv_map_point>(*message);
	frame->get_map_window()->center_view(point);
	paint_windows();

	std::string text = replace_keywords(get_string(type, "start_battle_attacked"), "%object_name", get_string(type, "name"));

	get_adventure_sound(k_adventure_sound_teleport_out)->play(get_sound_volume());
	ok_dialog(text, true, name);
	get_adventure_sound(k_adventure_sound_teleport_in)->play(get_sound_volume());
}

namespace
{
	// Looks for the army that keeps another from coming out of a gateway.
	class t_exit_scanner
	{
	public:
		t_exit_scanner(t_adventure_map& map, t_army* army, t_gateway_base const& exit, bool meet_own_army);

		t_army* get_blocking_army(t_adv_map_point& point);

	private:
		void scan_callback(t_adv_map_point const& trigger_point, t_adv_map_point const& point, bool& stop);

		t_army*               m_blocking_army;
		bool                  m_is_poor_choice; // that of an ally, which counts only if there is no other
		t_gateway_base const& m_exit;
		t_adventure_map&      m_map;
		t_army*               m_army;
		bool                  m_meet_own_army;
		t_adv_map_point       m_point;
	};

	t_exit_scanner::t_exit_scanner(t_adventure_map& map, t_army* army, t_gateway_base const& exit, bool meet_own_army)
		: m_blocking_army(NULL), m_is_poor_choice(false), m_exit(exit), m_map(map), m_army(army), m_meet_own_army(meet_own_army)
	{
	}

	t_army* t_exit_scanner::get_blocking_army(t_adv_map_point& point)
	{
		// Evidence: the debug build has the 8 bytes of this test in front of `trigger_point`, the
		// Mac compares the 0 of the constructor with 0 and jumps behind the scan. `== 0` for the
		// first and `!= 0` for the second exchange two operands in teleport_army.
		if (!m_blocking_army)
		{
			t_adv_map_point trigger_point;

			m_exit.scan_adjacent_spaces(bound_handler(*this, &t_exit_scanner::scan_callback), trigger_point);
		}
		if (m_blocking_army)
			point = m_point;
		return m_blocking_army;
	}

	VA(0x00723bf0, 0x27c)
	void t_exit_scanner::scan_callback(t_adv_map_point const& trigger_point, t_adv_map_point const& point, bool& stop)
	{
		t_adventure_tile const& tile = m_map.get_adv_tile(trigger_point);
		int const*              id;

		for (id = tile.triggers_begin(trigger_point.on_bridge); id != tile.triggers_end(trigger_point.on_bridge); id++)
		{
			t_army* army = m_map.get_adv_object(*id).get_army();

			if (army != NULL)
			{
				if (m_meet_own_army)
				{
					if (army->get_owner_number() == m_army->get_owner_number())
					{
						m_point = point;
						m_blocking_army = army;
						stop = true;
						return;
					}
					if ((m_blocking_army == NULL || m_is_poor_choice) && !same_team(army->get_owner(), m_army->get_owner()))
					{
						m_point = point;
						m_blocking_army = army;
						m_is_poor_choice = false;
					}
					else if (m_blocking_army == NULL)
					{
						m_point = point;
						m_blocking_army = army;
						m_is_poor_choice = true;
					}
				}
				else
				{
					if (!same_team(army->get_owner(), m_army->get_owner()))
					{
						m_point = point;
						m_blocking_army = army;
						stop = true;
						return;
					}
					if ((m_blocking_army == NULL || m_is_poor_choice) && army->get_owner_number() == m_army->get_owner_number())
					{
						m_point = point;
						m_blocking_army = army;
						m_is_poor_choice = false;
					}
					else if (m_blocking_army == NULL)
					{
						m_point = point;
						m_blocking_army = army;
						m_is_poor_choice = true;
					}
				}
			}
		}
	}
}

VA(0x00723e70, 0x10fe)
void t_gateway_base::teleport_army(t_gateway_base const& exit, t_army* army, t_adventure_frame* frame, bool meet_own_army,
                                   std::string const& text, t_handler_1<t_army*> handler)
{
	t_adv_map_point point;

	// Evidence: the debug build has the 4 bytes of the model in the frame.
	t_adv_actor_model const&       model = army->get_model(); // Dead in retail (never read)
	t_counted_ptr<t_adventure_map> map = get_map();
	t_adv_map_point                trigger_point;

	if (!exit.get_trigger_cell(trigger_point))
	{
		assert(false);
		trigger_point = exit.get_position();
	}
	if (!exit.find_adjacent_space(point, *army))
	{
		t_exit_scanner scanner(*map, army, exit, meet_own_army);
		t_army*        blocking_army = scanner.get_blocking_army(trigger_point);

		if (blocking_army == NULL)
		{
			if (!army->get_owner()->is_computer())
			{
				get_adventure_sound(k_adventure_sound_teleport_out)->play(get_sound_volume());
				ok_dialog(get_text("Denied_no_room"), true, get_name());
				get_adventure_sound(k_adventure_sound_teleport_in)->play(get_sound_volume());
			}
		}
		else
		{
			if (blocking_army->is_visible_to(map->get_local_player().get_team()))
			{
				frame->get_map_window()->center_view(blocking_army->get_position());
				paint_windows();
			}
			if (!meet_own_army && same_team(army->get_owner(), blocking_army->get_owner()))
			{
				if (army->get_owner() != NULL && !army->get_owner()->is_computer())
				{
					get_adventure_sound(k_adventure_sound_teleport_out)->play(get_sound_volume());

					std::string denied;

					if (army->get_owner_number() == blocking_army->get_owner_number())
						denied = get_text("denied_own_army");
					else
						denied = get_text("denied_allied_army");
					ok_dialog(denied, true, get_name());
					frame->get_map_window()->center_view(army->get_position());
					get_adventure_sound(k_adventure_sound_teleport_in)->play(get_sound_volume());
				}
				return;
			}
			if (blocking_army->get_owner() != NULL && !blocking_army->get_owner()->is_computer()
			    && !blocking_army->get_owner()->is_local())
				send_battle_message(blocking_army, exit.get_name());
			if (map->get_local_player_number() == army->get_owner_number()
			    || map->get_local_player_number() == blocking_army->get_owner_number())
			{
				// Evidence: the debug build has an assert here, on a bool that three getters give.
				// That it is this question is our reading.
				assert(!map->get_local_player().is_computer());
				get_adventure_sound(k_adventure_sound_teleport_out)->play(get_sound_volume());
				if (!same_team(army->get_owner(), blocking_army->get_owner()))
				{
					if (map->get_local_player_number() == army->get_owner_number())
						ok_dialog(get_text("start_battle"), true, get_name());
					else
						ok_dialog(get_text("start_battle_attacked"), true, exit.get_name());
				}
				get_adventure_sound(k_adventure_sound_teleport_in)->play(get_sound_volume());
			}
			blocking_army->touch_armies(army, army->get_position(),
			                            get_direction(get_angle(blocking_army->get_position() - trigger_point)), frame,
			                            blocking_army->get_position());
			if (!map->is_game_over() && map->get_local_player_number() == army->get_owner_number())
				frame->get_map_window()->center_view(army->get_position());
		}
		return;
	}
	if (!army->get_owner()->is_computer())
	{
		if (!text.empty())
			ok_dialog(text, true, get_name());
		get_adventure_sound(k_adventure_sound_teleport_out)->play(get_sound_volume());
	}

	bool recorded = army->get_map()->record_teleport_event(army, army->get_position(), point); // Dead in retail (never used)

	army->teleport(point);
	handler(army);
	army->update_state();
	frame->update_armies();
	if (!army->is_graveyard() && army->get_owner() != NULL && !army->get_owner()->is_computer())
		frame->select_army(army);
	frame->reset_pathfinder();
	frame->refresh_path();
	frame->set_view_level(frame->get_map_window()->get_view_level());
	paint_windows();
	if (!army->get_owner()->is_computer())
		get_adventure_sound(k_adventure_sound_teleport_in)->play(get_sound_volume());
	army->trigger_events();
	if (!map->is_game_over() && army->is_on_map())
		map->activate_trigger(army, trigger_point, get_direction(get_angle(point - trigger_point)), frame);
}
