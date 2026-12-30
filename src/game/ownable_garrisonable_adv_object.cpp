#include "precompiled.h"

#include "ownable_garrisonable_adv_object.h"

#include "abstract_script_action.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "adventure_sounds.h"
#include "army.h"
#include "dialog_garrison.h"
#include "enum_operators.h"
#include "map_version.h"
#include "music.h"
#include "player.h"
#include "script_context.h"
#include "script_targeting.h"
#include "sound.h"
#include "sound_cache.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"
#include "string_insensitive_compare.h"

#include <assert.h>

// Evidence: the places of the asserts and the lengths of their conditions are those of the debug
// build, the words are ours.

namespace
{
int const k_map_version = k_garrison_map_version_with_garrison;

int const k_version_with_garrison = 1; // in a saved game
int const k_version_with_events = 2;
int const k_version_with_can_remove_garrison = 3;
int const k_version_with_patrol = 4; // and with the place of the garrison
int const k_version_with_creature_array_version = 5;
int const k_version = k_version_with_creature_array_version;

// The version of the base object that belongs to a version of this one.
inline int to_owned_version(int version)
{
	return 0;
}
} // namespace

VA(0x007d3b30, 0x283)
t_ownable_garrisonable_adv_object::t_ownable_garrisonable_adv_object(std::string const& model_name)
	: t_owned_adv_object(model_name), m_can_remove_garrison(true)
{
	int i;

	for (i = 0; i < k_garrison_scriptable_event_count; i++)
		m_built_in_events[i] = t_counted_ptr<t_ownable_built_in_event>(new t_ownable_built_in_event);
}

bool t_ownable_garrisonable_adv_object::is_deleted_by_deletion_marker() const
{
	return false;
}

VA(0x007d3f60, 0x4b)
bool t_ownable_garrisonable_adv_object::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	unsigned short version = get<unsigned short>(stream);

	return read_data_from_map(stream, version);
}

VA(0x0080b610, 0x1d)
bool t_ownable_garrisonable_adv_object::is_triggered_by(t_creature_array const& army) const
{
	return !army.is_boat();
}

VA(0x007d3fb0, 0x199)
bool t_ownable_garrisonable_adv_object::read_data_from_map(std::streambuf& stream, unsigned short version)
{
	if (version > k_map_version)
		return false;

	t_player_color color;

	if (version >= k_garrison_map_version_with_owner)
	{
		color = static_cast<t_player_color>(get<unsigned char>(stream));
		if (color < 0 || color >= k_player_color_count)
			return false;
	}
	else
		color = k_player_gray;
	set_player_color(color);
	if (version >= k_garrison_map_version_with_garrison && color != k_player_gray)
		m_can_remove_garrison = get<unsigned char>(stream) != 0;
	else
		m_can_remove_garrison = true;
	return read_built_in_events_from_map(stream, version) && read_continuous_events_from_map(stream, version)
	       && read_timed_events_from_map(stream, version) && read_triggerable_events_from_map(stream, version)
	       && read_garrison_from_map(stream, version);
}

bool t_ownable_garrisonable_adv_object::read_built_in_events_from_map(std::streambuf& stream, unsigned short version)
{
	int i;

	if (version < k_garrison_map_version_with_garrison)
		return true;
	for (i = 0; i < k_garrison_scriptable_event_count; i++)
	{
		if (!m_built_in_events[i]->read_from_map(stream))
			return false;
	}
	return true;
}

VA(0x007d4150, 0x233)
bool t_ownable_garrisonable_adv_object::read_continuous_events_from_map(std::streambuf& stream, unsigned short version)
{
	unsigned short count;

	m_continuous_events.clear();
	if (version < k_garrison_map_version_with_garrison)
		return true;
	count = get<unsigned short>(stream);
	m_continuous_events.reserve(count);
	while (count != 0)
	{
		t_counted_ptr<t_ownable_continuous_event> event = new t_ownable_continuous_event;

		if (!event->read_from_map(stream))
			return false;
		m_continuous_events.push_back(event);
		count--;
	}
	return true;
}

bool t_ownable_garrisonable_adv_object::read_garrison_from_map(std::streambuf& stream, unsigned short version)
{
	bool has_garrison;

	if (version < k_garrison_map_version_with_garrison)
		has_garrison = false;
	else
		has_garrison = get<unsigned char>(stream) != 0;
	if (has_garrison)
	{
		if (!t_creature_array::read_from_map(stream))
			return false;
	}
	else
		t_creature_array::clear();
	return true;
}

VA(0x007d4390, 0x221)
bool t_ownable_garrisonable_adv_object::read_timed_events_from_map(std::streambuf& stream, unsigned short version)
{
	unsigned short count;

	m_timed_events.clear();
	if (version < k_garrison_map_version_with_garrison)
		return true;
	count = get<unsigned short>(stream);
	m_timed_events.reserve(count);
	while (count != 0)
	{
		t_counted_ptr<t_ownable_timed_event> event = new t_ownable_timed_event;

		if (!event->read_from_map(stream))
			return false;
		m_timed_events.push_back(event);
		count--;
	}
	return true;
}

VA(0x007d45c0, 0x225)
bool t_ownable_garrisonable_adv_object::read_triggerable_events_from_map(std::streambuf& stream, unsigned short version)
{
	unsigned short count;

	m_triggerable_events.clear();
	if (version < k_garrison_map_version_with_garrison)
		return true;
	count = get<unsigned short>(stream);
	m_triggerable_events.reserve(count);
	while (count != 0)
	{
		t_counted_ptr<t_ownable_triggerable_event> event = new t_ownable_triggerable_event;

		if (!event->read_from_map(stream))
			return false;
		m_triggerable_events.push_back(event);
		count--;
	}
	return true;
}

VA(0x007d47f0, 0x55)
bool t_ownable_garrisonable_adv_object::read(std::streambuf& stream, t_qualified_adv_object_type const& type)
{
	int version = get<unsigned short>(stream);

	return read_version(stream, type, version);
}

VA(0x007d4850, 0xd2)
bool t_ownable_garrisonable_adv_object::read_version(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	if (version < 0 || version > k_version)
		return false;
	if (!t_owned_adv_object::read(stream, type, to_owned_version(version)))
		return false;
	if (version >= k_version_with_garrison)
	{
		if (version < k_version_with_patrol)
		{
			if (!t_creature_array::read_version(stream, 0))
				return false;
		}
		else if (version < k_version_with_creature_array_version)
		{
			if (!t_creature_array::read_version(stream, 1))
				return false;
		}
		else if (!t_creature_array::read(stream))
			return false;
	}
	if (version >= k_version_with_events && !read_events(stream, version))
		return false;
	if (version >= k_version_with_can_remove_garrison)
		m_can_remove_garrison = get<unsigned char>(stream) != 0;
	else
		m_can_remove_garrison = true;
	return true;
}

VA(0x007d4930, 0x5ee)
bool t_ownable_garrisonable_adv_object::read_events(std::streambuf& stream, int version)
{
	int                                                      count;
	int                                                      script_version;
	t_garrison_scriptable_event                              event_type;
	std::vector<t_counted_ptr<t_ownable_timed_event> >       timed_events;
	std::vector<t_counted_ptr<t_ownable_triggerable_event> > triggerable_events;
	std::vector<t_counted_ptr<t_ownable_continuous_event> >  continuous_events;

	if (version >= 1)
	{
		script_version = get<unsigned short>(stream);
		for (event_type = k_garrison_event_begin_combat; event_type < k_garrison_scriptable_event_count; enum_incr(event_type))
		{
			t_counted_ptr<t_ownable_built_in_event> event = new t_ownable_built_in_event;

			if (!event->read(stream, script_version))
				return false;
			m_built_in_events[event_type] = event;
		}
		count = get<unsigned short>(stream);
		timed_events.reserve(count);
		while (count > 0)
		{
			t_counted_ptr<t_ownable_timed_event> event = new t_ownable_timed_event;

			if (!event->read(stream, script_version))
				return false;
			timed_events.push_back(event);
			count--;
		}
		count = get<unsigned short>(stream);
		triggerable_events.reserve(count);
		while (count > 0)
		{
			t_counted_ptr<t_ownable_triggerable_event> event = new t_ownable_triggerable_event;

			if (!event->read(stream, script_version))
				return false;
			triggerable_events.push_back(event);
			count--;
		}
		count = get<unsigned short>(stream);
		continuous_events.reserve(count);
		while (count > 0)
		{
			t_counted_ptr<t_ownable_continuous_event> event = new t_ownable_continuous_event;

			if (!event->read(stream, script_version))
				return false;
			continuous_events.push_back(event);
			count--;
		}
	}
	m_timed_events.swap(timed_events);
	m_triggerable_events.swap(triggerable_events);
	m_continuous_events.swap(continuous_events);
	return true;
}

VA(0x007d4f20, 0xac)
bool t_ownable_garrisonable_adv_object::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, k_version);
	if (!t_owned_adv_object::write(stream) || !t_creature_array::write(stream) || !write_events(stream))
		return false;
	put<unsigned char>(stream, m_can_remove_garrison);
	return true;
}

VA(0x007d4fd0, 0x1f7)
bool t_ownable_garrisonable_adv_object::write_events(std::streambuf& stream) const
{
	t_garrison_scriptable_event event_type;
	int                         i;
	int                         count;

	put<unsigned short>(stream, t_abstract_script_action::get_version());
	for (event_type = k_garrison_event_begin_combat; event_type < k_garrison_scriptable_event_count; enum_incr(event_type))
	{
		if (!m_built_in_events[event_type]->write(stream))
			return false;
	}
	count = m_timed_events.size();
	put<unsigned short>(stream, count);
	for (i = 0; i < count; i++)
	{
		if (!m_timed_events[i]->write(stream))
			return false;
	}
	count = m_triggerable_events.size();
	put<unsigned short>(stream, count);
	for (i = 0; i < count; i++)
	{
		if (!m_triggerable_events[i]->write(stream))
			return false;
	}
	count = m_continuous_events.size();
	put<unsigned short>(stream, count);
	for (i = 0; i < count; i++)
	{
		if (!m_continuous_events[i]->write(stream))
			return false;
	}
	return true;
}

VA(0x007d51d0, 0x6e)
bool t_ownable_garrisonable_adv_object::preplacement(t_adventure_map& map, int pass)
{
	bool      result = t_owned_adv_object::preplacement(map, pass);
	t_player* player = map.get_player(get_player_color());
	bool      garrison_result = t_creature_array::preplacement(map, pass, player);

	return result || garrison_result;
}

VA(0x007d5240, 0x10)
void t_ownable_garrisonable_adv_object::read_postplacement(t_adventure_map& map)
{
	t_owned_adv_object::read_postplacement(map);
	t_creature_array::read_postplacement(map);
}

// Evidence: folded with t_creature_bank::on_event_record_start. The Mac version has it
// at this place (0x3fa2c0).
void t_ownable_garrisonable_adv_object::on_event_record_start()
{
	t_owned_adv_object::on_event_record_start();
	if (m_map != NULL && m_map->get_saved_game_version() >= 0
	    && m_map->get_saved_game_version() < k_saved_game_version_with_object_states)
		m_map->cache_adventure_object_state(this);
}

VA(0x007d5250, 0x2b)
void t_ownable_garrisonable_adv_object::process_new_day()
{
	t_creature_array::process_new_day(get_owner_number() < 0);
	t_owned_adv_object::process_new_day();
}

VA(0x007d5280, 0x67)
void t_ownable_garrisonable_adv_object::set_owner(int player_number)
{
	if (get_owner() != NULL)
		get_owner()->remove_garrison(this);
	t_owned_adv_object::set_owner(player_number);
	if (get_owner() != NULL)
		get_owner()->add_garrison(this);
}

VA(0x007d52f0, 0x52)
void t_ownable_garrisonable_adv_object::initialize(t_adventure_map& map)
{
	t_owned_adv_object::initialize(map);
	t_creature_array::initialize();
	if (get_owner_number() >= 0)
		get_owner()->add_garrison(this);
	if (m_map != NULL)
		m_map->cache_adventure_object_state(this);
}

VA(0x007d5350, 0x51)
void t_ownable_garrisonable_adv_object::destroy()
{
	if (get_owner_number() >= 0)
		get_owner()->remove_garrison(this);
	get_map()->remove(this);
	t_owned_adv_object::destroy();
}

VA(0x007d53b0, 0x4c)
void t_ownable_garrisonable_adv_object::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_owned_adv_object::place(map, point);
	if (get_owner_number() >= 0)
		get_owner()->add_garrison(this);
	map.add(this);
}

VA(0x0080bc70, 0x1c)
int t_ownable_garrisonable_adv_object::compute_scouting_range() const
{
	int result = t_owned_adv_object::compute_scouting_range();
	int garrison_range = t_creature_array::compute_scouting_range();

	if (garrison_range > result)
		return garrison_range;
	return result;
}

// Retail bug: the script does not get the object, which those of the other events get. So "change
// owner" does nothing in the four standard events of a mine or a garrison. In a town it works.
VA(0x007d5400, 0x342)
void t_ownable_garrisonable_adv_object::execute_script(t_garrison_scriptable_event event, t_army* army)
{
	assert(event >= 0 && event < k_garrison_scriptable_event_count && m_built_in_events[event] != NULL);

	t_counted_ptr<t_ownable_built_in_event>& trigger = m_built_in_events[event];

	if (!trigger->ownership_test(get_owner()))
		return;

	t_counted_ptr<t_adventure_map> map = get_map();
	t_adventure_frame*             frame = get_adventure_frame();

	trigger->execute_effects(map->get_current_player(), frame);
	if (map->is_game_over())
		return;
	frame->update();

	t_abstract_script_action const& script = trigger->get_script();

	script.execute(t_script_context_town(map.get(), NULL, this, army, army->get_owner(), &army->get_position(), NULL));
	if (map->is_game_over())
		return;
	frame->update();
	post_execute_validate(this);
	post_execute_validate(army);
	if (t_abstract_script_action::pending_removal())
	{
		t_abstract_script_action::clear_removal();
		trigger = new t_ownable_built_in_event;
	}
	map->process_continuous_events(frame);
	if (map->is_game_over())
		return;
	frame->update();
}

// Retail bug: here and in the next two the heroes of the garrison are forgotten. An army and a town
// ask each of their heroes for events, too. So the timed, continuous and triggerable events of a
// hero do not happen while he or she stands in a mine or a garrison.
//
// Retail bug: the day also has to be that of the owner. So the timed events for "no player" of a
// place that belongs to nobody never happen, though ownership_test() has an answer for them. The
// abandoned mine has the same.
VA(0x007d5750, 0x2be)
bool t_ownable_garrisonable_adv_object::process_timed_events(t_adventure_map& map, bool new_day)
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

				script.execute(t_script_context_town(&map, this, this, NULL, NULL, &get_position(), NULL));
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
	return result;
}

VA(0x007d5a10, 0x236)
bool t_ownable_garrisonable_adv_object::process_continuous_events(t_adventure_map& map)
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

			script.execute(t_script_context_town(&map, this, this, NULL, NULL, &get_position(), NULL));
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
	return result;
}

VA(0x007d5c50, 0x267)
bool t_ownable_garrisonable_adv_object::process_triggerable_events(t_adventure_map& map, std::string const& name)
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

			script.execute(t_script_context_town(&map, this, this, NULL, NULL, &get_position(), NULL));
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
	return result;
}

VA(0x007d5ec0, 0x269)
void t_ownable_garrisonable_adv_object::copy_events(
	t_counted_ptr<t_ownable_built_in_event>                        built_in_events[k_garrison_scriptable_event_count],
	std::vector<t_counted_ptr<t_ownable_continuous_event> > const& continuous_events,
	std::vector<t_counted_ptr<t_ownable_timed_event> > const&      timed_events,
	std::vector<t_counted_ptr<t_ownable_triggerable_event> > const& triggerable_events)
{
	int i;

	for (i = 0; i < k_garrison_scriptable_event_count; i++)
		m_built_in_events[i] = built_in_events[i];
	m_continuous_events = continuous_events;
	m_timed_events = timed_events;
	m_triggerable_events = triggerable_events;
}

VA(0x007d6130, 0x7)
t_ownable_garrisonable_adv_object* t_ownable_garrisonable_adv_object::get_ownable_garrison()
{
	return this;
}

VA(0x007d6140, 0x79)
bool t_ownable_garrisonable_adv_object::get_virtual_position(t_adv_map_point& result) const
{
	if (find_adjacent_space(result, get_garrison()))
	{
		result.on_bridge = false;
		return true;
	}
	return false;
}

void t_ownable_garrisonable_adv_object::on_begin_turn()
{
	t_creature_array::on_begin_turn();
	t_owned_adv_object::on_begin_turn();
}

void t_ownable_garrisonable_adv_object::on_end_turn()
{
	t_creature_array::on_end_turn();
	t_owned_adv_object::on_end_turn();
}

VA(0x007d61c0, 0x8)
t_skill_mastery t_ownable_garrisonable_adv_object::get_anti_stealth_level() const
{
	return t_creature_array::get_anti_stealth_level();
}

VA(0x007d61d0, 0x5fa)
void t_ownable_garrisonable_adv_object::run_garrison_dialog(t_army* army)
{
	std::string message;

	if (army == NULL)
	{
		assert(get_map()->get_local_player_number() == get_owner_number());
		if (can_remove_garrison())
			message = get_text("view_garrison");
		else
			message = get_text("view_garrison_no_remove");
	}
	else if (army->get_owner_number() == get_owner_number())
	{
		if (can_remove_garrison())
			message = get_text("visit_garrison");
		else
			message = get_text("visit_garrison_no_remove");
	}
	else
	{
		if (can_remove_garrison())
			message = get_text("visit_garrison_ally");
		else
			message = get_text("visit_garrison_no_remove_ally");
	}

	t_counted_ptr<t_dialog_garrison> dialog;

	dialog = new t_dialog_garrison(get_adventure_frame());
	dialog->init_dialog(army, this, get_text("Name"), message);

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_military)->play(get_sound_volume());
	dialog->run_modal();
	play_music(music);
}

VA(0x007d67d0, 0x25b)
void t_ownable_garrisonable_adv_object::place_gravestone()
{
	assert(!empty());

	t_adventure_map*      map = get_map();
	t_counted_ptr<t_army> army = new t_army(this);

	army->set_owner(get_owner_number());

	bool            found = false;
	t_adv_map_point position;
	t_adv_map_point point;

	if (get_trigger_cell(point) && map->is_open(point, *army))
	{
		position = point;
		found = true;
	}
	if (!found && find_adjacent_space(point, *army))
	{
		position = point;
		found = true;
	}
	if (!found && find_nearby_space(point, *army))
	{
		position = point;
		found = true;
	}
	assert(found);
	if (!found)
		position = get_position();
	army->place(*map, position);
}

VA(0x007d6a30, 0x5e)
bool t_ownable_garrisonable_adv_object::select_on_map()
{
	t_adventure_map* map = get_map();

	if (map == NULL || !is_on_map())
		return false;

	t_adventure_map_window* window = map->get_map_window();

	if (window == NULL)
		return false;
	window->center_view(get_position());
	return true;
}

// Evidence: folded with t_adv_dwelling::update_state. The Mac version has it at
// this place (0x3f88f0).
void t_ownable_garrisonable_adv_object::update_state()
{
	t_owned_adv_object::update_state();
	if (m_map != NULL)
		m_map->record_update_event(this, false);
}
