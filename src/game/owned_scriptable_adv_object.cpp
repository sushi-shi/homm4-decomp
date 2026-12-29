#include "precompiled.h"

#include "owned_scriptable_adv_object.h"

#include "abstract_script_action.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "player.h"
#include "script_context.h"
#include "streambuf_operators.h"
#include "string_insensitive_compare.h"

static int const k_version = 2;

VA(0x007d6f50, 0x1d5)
void t_owned_scriptable_adv_object::copy_events(t_owned_scriptable_adv_object& destination, t_owned_scriptable_adv_object const& source)
{
	destination.m_events = source.m_events;
}

int t_owned_scriptable_adv_object::get_version() const
{
	return k_version;
}

VA(0x007d7130, 0x57)
bool t_owned_scriptable_adv_object::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	assert(version >= 0 && version <= k_version);
	if (version < 1)
		return true;
	if (!t_owned_adv_object::read(stream, type, version))
		return false;
	return version < 2 || read_events(stream, version);
}

VA(0x007d7190, 0xda)
bool t_owned_scriptable_adv_object::write(std::streambuf& stream) const
{
	return t_owned_adv_object::write(stream) && write_events(stream);
}

VA(0x007d7270, 0x8e)
bool t_owned_scriptable_adv_object::read_from_map(std::streambuf& stream, t_progress_handler* handler, int version)
{
	t_player_color color;

	assert(version >= 0 && version <= k_version);
	if (version >= 1)
	{
		color = static_cast<t_player_color>(get<unsigned char>(stream));
		if (color < 0 || color >= k_player_color_count)
			return false;
	}
	else
		color = k_player_gray;
	set_player_color(color);
	return version < 2 || read_events_from_map(stream, version);
}

VA(0x007d7300, 0x288)
bool t_owned_scriptable_adv_object::read_events(std::streambuf& stream, int version)
{
	int script_version = get<unsigned short>(stream);

	if (script_version < 0 || script_version > t_abstract_script_action::get_version())
		return false;

	int            count = get<unsigned short>(stream);
	t_event_vector events;

	events.reserve(count);
	while (count > 0)
	{
		t_counted_ptr<t_ownable_triggerable_event> event = new t_ownable_triggerable_event;

		if (!event->read(stream, script_version))
			return false;
		events.push_back(event);
		count--;
	}
	m_events.swap(events);
	return true;
}

VA(0x007d7590, 0x24e)
bool t_owned_scriptable_adv_object::read_events_from_map(std::streambuf& stream, int version)
{
	int            count = get<unsigned short>(stream);
	t_event_vector events;

	events.reserve(count);
	while (count > 0)
	{
		t_counted_ptr<t_ownable_triggerable_event> event = new t_ownable_triggerable_event;

		if (!event->read_from_map(stream))
			return false;
		events.push_back(event);
		count--;
	}
	m_events.swap(events);
	return true;
}

bool t_owned_scriptable_adv_object::write_events(std::streambuf& stream) const
{
	put<unsigned short>(stream, t_abstract_script_action::get_version());
	put<unsigned short>(stream, m_events.size());

	t_event_vector::const_iterator i;
	t_event_vector::const_iterator end = m_events.end();

	for (i = m_events.begin(); i != end; i++)
	{
		if (!(*i)->write(stream))
			return false;
	}
	return true;
}

VA(0x007d77e0, 0x1cc)
bool t_owned_scriptable_adv_object::process_triggerable_events(t_adventure_map& map, std::string const& name)
{
	bool result = false;
	int  count = m_events.size();
	int  i;

	for (i = 0; i < count; i++)
	{
		t_counted_ptr<t_ownable_triggerable_event>& event = m_events[i];

		if (string_insensitive_compare(event->get_name(), name) == 0 && event->ownership_test(get_owner()))
		{
			event->execute_effects(map.get_current_player(), get_adventure_frame());

			t_abstract_script_action const& script = event->get_script();

			script.execute(t_script_context_object(&map, this));
			if (map.is_game_over())
				return false;
			if (t_abstract_script_action::pending_removal())
			{
				t_abstract_script_action::clear_removal();
				event = new t_ownable_triggerable_event;
			}
			result = true;
		}
	}
	if (result)
		get_adventure_frame()->update();
	return result;
}
