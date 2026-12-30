#include "precompiled.h"

#include "quest_site.h"

#include "adv_border_guard.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "army.h"
#include "creature_array.h"
#include "enum_operators.h"
#include "mouse_event.h"
#include "music.h"
#include "object_registration.h"
#include "path_search_type.h"
#include "player.h"
#include "progress_handler.h"
#include "script_context.h"
#include "script_sequence.h"
#include "script_simple_expression.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"

namespace
{
	// The newest version each quest object has in a map file (k_map_version) and in a saved game
	// (k_version). The first pair belongs to the part all of them share, which a quest gate
	// extends directly; a quest guard and a seer's hut extend the quest site, which extends that
	// shared part. An object reads its base from a map with the base's version number, and
	// to_base_map_format_version() gives the one that goes with a version of the object.
	int const k_site_map_version = 1;
	int const k_site_version_with_completed = 3;
	int const k_site_version = k_site_version_with_completed;

	namespace quest_gate_details
	{
		int const k_map_version = 1;
		int const k_version = 2;

		inline int to_base_map_format_version(int version)
		{
			if (version < 1)
				return 0;
			return 1;
		}
	}

	namespace quest_site_details
	{
		int const k_map_version = 2;
		int const k_version_with_base_version = 3; // the part of the base class has a version of its own
		int const k_version = k_version_with_base_version;

		inline int to_base_map_format_version(int version)
		{
			if (version < 1)
				return 0;
			return 1;
		}
	}

	namespace quest_guard_details
	{
		int const k_map_version = 2;
		int const k_version_with_base_version = 3; // the part of the base class has a version of its own
		int const k_version = k_version_with_base_version;

		inline int to_base_map_format_version(int version)
		{
			if (version < 1)
				return 0;
			if (version < 2)
				return 1;
			return 2;
		}
	}

	namespace seers_hut_details
	{
		int const k_map_version_with_completion_script = 2; // before, it stands behind the text of the hut
		int const k_map_version = k_map_version_with_completion_script;
		int const k_version_with_completion_script = 2;
		int const k_version_with_base_version = 3; // the part of the base class has a version of its own
		int const k_version = k_version_with_base_version;

		inline int to_base_map_format_version(int version)
		{
			if (version < 1)
				return 0;
			if (version < k_map_version_with_completion_script)
				return 1;
			return 2;
		}
	}

	DATA_AT(0x00ac165c)
	t_object_registration<t_quest_gate> g_quest_gate_registration(k_adv_object_quest_gate);
	DATA_AT(0x00ac1658)
	t_object_registration<t_quest_guard> g_quest_guard_registration(k_adv_object_quest_guard);
	DATA_AT(0x00ac1654)
	t_object_registration<t_seers_hut> g_seers_hut_registration(k_adv_object_seers_hut);
}

VA(0x007ed1b0, 0x1ff)
t_quest_origin_site::t_quest_origin_site(t_stationary_adventure_object const& other)
	: t_stationary_adventure_object(other), m_completion_condition(new t_script_boolean_expression<k_script_boolean_false>),
	  m_triggered_script(new t_script_action<k_script_sequence>)
{
	m_visited.reset();
}

t_abstract_script_boolean_expression const& t_quest_origin_site::get_completion_condition() const
{
	assert(m_completion_condition.get() != NULL);
	return *m_completion_condition;
}

// Dead in retail (never called).
t_abstract_script_action const& t_quest_origin_site::get_triggered_script() const
{
	assert(m_triggered_script.get() != NULL);
	return *m_triggered_script;
}

VA(0x007ed680, 0x2ff)
bool t_quest_origin_site::read_version(std::streambuf& stream, int version, int* script_version)
{
	assert(version >= 0 && version <= k_site_version);
	if (version < 0 || version > k_site_version)
		return false;
	if (version < 1)
		return true;
	if (!read_string16(stream, m_site_name) || !read_string16(stream, m_quest_log_entry)
	    || !read_string16(stream, m_proposal_message) || !read_string16(stream, m_progress_message))
		return false;

	int visited;
	int completed;
	int i;

	if (version < 2)
		visited = 0;
	else
		visited = get<unsigned short>(stream);
	m_visited.reset();
	for (i = 0; i < k_max_players; i++)
	{
		if (visited & (1 << i))
			m_visited.set(i);
	}
	if (version < k_site_version_with_completed)
		completed = 0;
	else
		completed = get<unsigned short>(stream);
	m_completed.reset();
	for (i = 0; i < k_max_players; i++)
	{
		if (completed & (1 << i))
			m_completed.set(i);
	}

	int                                     new_script_version = get<unsigned short>(stream);
	t_counted_ptr<t_abstract_script_action> script = t_abstract_script_action::reconstruct(stream, new_script_version);

	if (script.get() == NULL)
		return false;
	m_triggered_script = script;

	t_counted_ptr<t_abstract_script_boolean_expression> condition =
		t_abstract_script_boolean_expression::reconstruct(stream, new_script_version);

	if (condition.get() == NULL)
		return false;
	m_completion_condition = condition;
	if (script_version != NULL)
		*script_version = new_script_version;
	return true;
}

bool t_quest_origin_site::read_data(std::streambuf& stream, int* script_version)
{
	int version = get<short>(stream);

	return read_version(stream, version, script_version);
}

VA(0x007ed980, 0x1af)
bool t_quest_origin_site::read_from_map_impl(std::streambuf& stream, t_progress_handler* handler, int version)
{
	assert(version >= 0 && version <= k_site_map_version);
	if (version < 1)
		return true;
	if (!read_string16(stream, m_site_name) || !read_string16(stream, m_quest_log_entry)
	    || !read_string16(stream, m_proposal_message) || !read_string16(stream, m_progress_message))
		return false;

	t_counted_ptr<t_abstract_script_action> script = t_abstract_script_action::reconstruct_from_map(stream);

	if (script.get() == NULL)
		return false;
	m_triggered_script = script;

	t_counted_ptr<t_abstract_script_boolean_expression> condition =
		t_abstract_script_boolean_expression::reconstruct_from_map(stream);

	if (condition.get() == NULL)
		return false;
	m_completion_condition = condition;
	return true;
}

VA(0x007edb30, 0x1b)
void t_quest_origin_site::initialize(t_adventure_map& map)
{
	t_stationary_adventure_object::initialize(map);
	map.cache_adventure_object_state(this);
}

// Evidence: folded with t_creature_bank::on_event_record_start. The Mac version has it
// at this place (0x416420).
void t_quest_origin_site::on_event_record_start()
{
	t_stationary_adventure_object::on_event_record_start();
	if (m_map != NULL && m_map->get_saved_game_version() >= 0
	    && m_map->get_saved_game_version() < k_saved_game_version_with_object_states)
		m_map->cache_adventure_object_state(this);
}

VA(0x007edb50, 0x2e3)
bool t_quest_origin_site::write_impl(std::streambuf& stream) const
{
	put<short>(stream, k_site_version);
	if (!write_string16(stream, m_site_name) || !write_string16(stream, m_quest_log_entry)
	    || !write_string16(stream, m_proposal_message) || !write_string16(stream, m_progress_message))
		return false;

	int visited = 0;
	int completed = 0;
	int i;

	for (i = 0; i < k_max_players; i++)
	{
		if (m_visited.test(i))
			visited |= 1 << i;
	}
	put<short>(stream, visited);
	for (i = 0; i < k_max_players; i++)
	{
		if (m_completed.test(i))
			completed |= 1 << i;
	}
	put<short>(stream, completed);
	put<short>(stream, t_abstract_script_action::get_version());
	return m_triggered_script->write(stream) && m_completion_condition->write(stream);
}

VA(0x007ede40, 0xa6)
void t_quest_origin_site::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_stationary_adventure_object::place(map, point);

	t_player_color i;

	for (i = k_player_red; i < k_max_players; enum_incr(i))
	{
		if (!m_visited[i] || m_completed[i])
			continue;

		t_player* player = map.get_player(i);

		if (player == NULL)
			continue;
		player->add(this);
	}
}

void t_quest_origin_site::set_visited(t_player_color color, bool visited)
{
	assert(color >= 0 && color < k_max_players);
	m_visited.set(color, visited);
}

bool t_quest_origin_site::get_visited(t_player_color color) const
{
	assert(color >= 0 && color < k_max_players);
	return m_visited.test(color);
}

void t_quest_origin_site::set_completed(t_player_color color, bool completed)
{
	assert(color >= 0 && color < k_max_players);
	m_completed.set(color, completed);
}

bool t_quest_origin_site::get_completed(t_player_color color) const
{
	assert(color >= 0 && color < k_max_players);
	return m_completed.test(color);
}

VA(0x007edef0, 0x12e)
std::string t_quest_origin_site::get_name() const
{
	return get_site_name();
}

VA(0x007ee020, 0x270)
void t_quest_origin_site::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	t_player_color  color = get_map()->get_local_player().get_color();
	t_skill_mastery level = get_information_level();

	if (!m_visited[color] && level < k_mastery_basic)
		show_popup_text(get_text("help"), event.screen_point);
	else if (!m_completed[color])
		show_popup_text(get_quest_log_entry(), event.screen_point);
	else
		show_popup_text(get_text("completed"), event.screen_point);
}

VA(0x007ee2a0, 0x3c8)
void t_quest_origin_site::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                           t_adventure_frame* frame)
{
	t_counted_ptr<t_quest_origin_site> self = this;

	assert(army != NULL);

	t_player* player = army->get_owner();

	assert(player != NULL);
	if (player == NULL)
		return;

	t_player_color        color = player->get_color();
	bool                  is_visited = get_visited(color);
	bool                  is_complete = get_completed(color);
	// Chosen for the match, not proven: the debug build has 4 bytes in its frame here that nothing
	// reads; the name is ours.
	int                   count;
	t_script_context_army context(frame->get_map(), &army->get_creatures(), army->get_owner(), NULL, NULL, &point, NULL);

	m_triggered_script->execute(context);
	if (m_triggered_script->pending_removal())
	{
		m_triggered_script->clear_removal();
		m_triggered_script = new t_script_action<k_script_sequence>;
	}
	if (frame->get_map()->is_game_over())
		return;
	if (!is_visited)
	{
		on_initial_visit(army, point, direction, frame);
		is_complete = get_completion_condition().evaluate(context);
		if (is_complete)
			on_complete(army, point, direction, frame);
	}
	else if (!is_complete)
	{
		is_complete = get_completion_condition().evaluate(context);
		if (is_complete)
			on_complete(army, point, direction, frame);
		else
			on_revisited(army, point, direction, frame);
	}
	else
		on_completed(army, point, direction, frame);
}

VA(0x007ee670, 0x2b2)
void t_quest_origin_site::on_initial_visit(t_army* army, t_level_map_point_2d point, t_direction direction, t_adventure_frame* frame)
{
	std::string const& text = get_proposal_message();

	if (!text.empty() && !army->get_owner()->is_computer())
	{
		t_sound_cache music = get_music_playing();

		stop_music();
		get_dialog_sound(k_dialog_sound_quest)->play(get_sound_volume());
		ok_dialog(text, false);
		play_music(music);
	}
	set_visited(army->get_owner()->get_color(), true);

	t_player* player = army->get_owner();

	player->add(this);
}

VA(0x007ee930, 0x88)
void t_quest_origin_site::on_complete(t_army* army, t_level_map_point_2d point, t_direction direction, t_adventure_frame* frame)
{
	set_completed(army->get_owner()->get_color(), true);
	army->get_owner()->inc_quests_completed();

	t_player* player = army->get_owner();

	player->remove(this);
}

VA(0x007ee9c0, 0x3)
void t_quest_origin_site::on_completed(t_army* army, t_level_map_point_2d point, t_direction direction, t_adventure_frame* frame)
{
}

VA(0x007ee9d0, 0x1e6)
void t_quest_origin_site::on_revisited(t_army* army, t_level_map_point_2d point, t_direction direction, t_adventure_frame* frame)
{
	std::string const& text = get_progress_message();

	if (!text.empty() && !army->get_owner()->is_computer())
	{
		t_sound_cache music = get_music_playing();

		stop_music();
		get_dialog_sound(k_dialog_sound_quest)->play(get_sound_volume());
		ok_dialog(text, false);
		play_music(music);
	}
}

bool t_quest_origin_site::is_completed(t_creature_array const& army) const
{
	if (army.get_owner() == NULL)
		return false;
	return m_completion_condition->evaluate(
		t_expression_context_army(army.get_map(), &army, army.get_owner(), NULL, NULL, &army.get_position()));
}

VA(0x007eebc0, 0x19)
void t_quest_origin_site::update_state()
{
	t_stationary_adventure_object::update_state();
	if (m_map != NULL)
		m_map->record_update_event(this, false);
}

int t_quest_gate::get_version() const
{
	return quest_gate_details::k_version;
}

VA(0x007eebe0, 0x8a)
bool t_quest_gate::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	assert(version >= 0 && version <= quest_gate_details::k_version);
	if (version < 1)
		return read_version(stream, 0, NULL);
	if (version < 2)
		return read_version(stream, 1, NULL);
	return read_data(stream, NULL);
}

VA(0x007eec70, 0x70)
bool t_quest_gate::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > quest_gate_details::k_map_version)
		return false;
	return read_from_map_impl(stream, handler, quest_gate_details::to_base_map_format_version(version));
}

VA(0x007eece0, 0xd)
bool t_quest_gate::write(std::streambuf& stream) const
{
	return write_impl(stream);
}

VA(0x007eecf0, 0x103)
bool t_quest_gate::blocks_army(t_creature_array const& army, t_path_search_type search_type) const
{
	if (search_type == k_path_search_open)
		return true;
	if (army.empty() && search_type == k_path_search_visible)
		return true;
	return !is_completed(army);
}

// Retail bug: a gate never becomes completed. Whoever fulfils its condition passes without a visit,
// so on_complete is not reached: a player who was once refused keeps the gate in the quest log, a
// right click never says that the gate can be passed, and the quest does not count for the score.
VA(0x007eee00, 0xd1)
bool t_quest_gate::is_triggered_by(t_creature_array const& army) const
{
	return !is_completed(army);
}

VA(0x007eeee0, 0x1af)
bool t_quest_gate::trigger_event(t_army& army)
{
	t_counted_ptr<t_quest_gate> self = this;
	t_player*                   owner = army.get_owner();

	if (owner == NULL)
		return false;

	t_script_context_army context(army.get_map(), &army.get_creatures(), army.get_owner(), NULL, NULL,
	                              &army.get_position(), NULL);

	m_triggered_script->execute(context);
	if (m_triggered_script->pending_removal())
	{
		m_triggered_script->clear_removal();
		m_triggered_script = new t_script_action<k_script_sequence>;
	}
	return true;
}

VA(0x007ef090, 0x126)
t_quest_site::t_quest_site(t_stationary_adventure_object const& other)
	: t_quest_origin_site(other), m_completion_script(new t_script_action<k_script_sequence>)
{
}

t_abstract_script_action const& t_quest_site::get_completion_script() const
{
	assert(m_completion_script.get() != NULL);
	return *m_completion_script;
}

VA(0x007ef350, 0xb9)
bool t_quest_site::read_completion_script(std::streambuf& stream, int version)
{
	t_counted_ptr<t_abstract_script_action> script = t_abstract_script_action::reconstruct(stream, version);

	if (script.get() == NULL)
		return false;
	m_completion_script = script;
	return true;
}

VA(0x007ef410, 0xb4)
bool t_quest_site::read_completion_script_from_map(std::streambuf& stream)
{
	t_counted_ptr<t_abstract_script_action> script = t_abstract_script_action::reconstruct_from_map(stream);

	if (script.get() == NULL)
		return false;
	m_completion_script = script;
	return true;
}

VA(0x007ef4d0, 0xf1)
bool t_quest_site::read_version(std::streambuf& stream, int version, int* script_version)
{
	int new_script_version;

	assert(version >= 0 && version <= quest_site_details::k_version);
	if (version < 0 || version > quest_site_details::k_version)
		return false;
	if (version < 1)
	{
		if (!t_quest_origin_site::read_version(stream, 0, &new_script_version))
			return false;
	}
	else if (version < quest_site_details::k_version_with_base_version)
	{
		if (!t_quest_origin_site::read_version(stream, 1, &new_script_version))
			return false;
	}
	else if (!t_quest_origin_site::read_data(stream, &new_script_version))
		return false;
	if (version < 1)
		return true;
	if (script_version != NULL)
		*script_version = new_script_version;
	return read_string16(stream, m_completion_question)
	       && (version < 2 || read_completion_script(stream, new_script_version));
}

bool t_quest_site::read_data(std::streambuf& stream, int* script_version)
{
	int version = get<short>(stream);

	return read_version(stream, version, script_version);
}

bool t_quest_site::read_from_map_impl(std::streambuf& stream, t_progress_handler* handler, int version)
{
	assert(version >= 0 && version <= quest_site_details::k_map_version);
	if (!t_quest_origin_site::read_from_map_impl(stream, handler, quest_site_details::to_base_map_format_version(version)))
		return false;
	if (version < 1)
		return true;
	return read_string16(stream, m_completion_question) && (version < 2 || read_completion_script_from_map(stream));
}

bool t_quest_site::write_impl(std::streambuf& stream) const
{
	put<short>(stream, quest_site_details::k_version);
	return t_quest_origin_site::write_impl(stream) && write_string16(stream, m_completion_question)
	       && m_completion_script->write(stream);
}

VA(0x007ef5d0, 0x199)
void t_quest_site::on_complete(t_army* army, t_level_map_point_2d point, t_direction direction, t_adventure_frame* frame)
{
	std::string const& text = get_completion_question();

	if (!text.empty() && !army->get_owner()->is_computer())
	{
		if (!yes_no_dialog(text))
			return;
	}
	get_completion_script().execute(
		t_script_context_army(army->get_map(), &army->get_creatures(), army->get_owner(), NULL, NULL,
		                      &army->get_position(), NULL));
	if (get_completion_script().pending_removal())
		get_completion_script().clear_removal();
	if (army->get_map()->is_game_over())
		return;
	t_quest_origin_site::on_complete(army, point, direction, frame);
}

int t_quest_guard::get_version() const
{
	return quest_guard_details::k_version;
}

VA(0x007ef770, 0x6c)
bool t_quest_guard::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	assert(version >= 0 && version <= quest_guard_details::k_version);
	if (version < quest_guard_details::k_version_with_base_version)
		return read_version(stream, version, NULL);
	return read_data(stream, NULL);
}

VA(0x007ef7e0, 0xc9)
bool t_quest_guard::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > quest_guard_details::k_map_version)
		return false;
	return read_from_map_impl(stream, handler, quest_guard_details::to_base_map_format_version(version));
}

VA(0x007ef8b0, 0xbd)
bool t_quest_guard::write(std::streambuf& stream) const
{
	return write_impl(stream);
}

VA(0x007ef970, 0x8f)
void t_quest_guard::on_complete(t_army* army, t_level_map_point_2d point, t_direction direction, t_adventure_frame* frame)
{
	t_quest_site::on_complete(army, point, direction, frame);
	if (get_completed(army->get_owner()->get_color()))
	{
		remove_chains(*this);
		frame->get_map()->remove_object(this);
	}
}

int t_seers_hut::get_version() const
{
	return seers_hut_details::k_version;
}

VA(0x007efa00, 0xbf)
bool t_seers_hut::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	int script_version;

	assert(version >= 0 && version <= seers_hut_details::k_version);
	if (version < seers_hut_details::k_version_with_base_version)
	{
		if (!read_version(stream, version, &script_version))
			return false;
	}
	else if (!read_data(stream, &script_version))
		return false;
	if (version < 1)
		return true;
	return read_string16(stream, m_completed_message)
	       && (version >= seers_hut_details::k_version_with_completion_script || read_completion_script(stream, script_version));
}

VA(0x007efac0, 0x103)
bool t_seers_hut::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > seers_hut_details::k_map_version)
		return false;
	if (!read_from_map_impl(stream, handler, seers_hut_details::to_base_map_format_version(version)))
		return false;
	if (version < 1)
		return true;
	return read_string16(stream, m_completed_message)
	       && (version >= seers_hut_details::k_map_version_with_completion_script || read_completion_script_from_map(stream));
}

VA(0x007efbd0, 0x113)
bool t_seers_hut::write(std::streambuf& stream) const
{
	return write_impl(stream) && write_string16(stream, m_completed_message);
}

VA(0x007efcf0, 0x111)
void t_seers_hut::on_completed(t_army* army, t_level_map_point_2d point, t_direction direction, t_adventure_frame* frame)
{
	if (!m_completed_message.empty() && !army->get_owner()->is_computer())
		ok_dialog(m_completed_message, false);
}
