#include "precompiled.h"

#include "adventure_map.h"

#include <list>

#include "adv_object_type.h"
#include "adventure_object.h"
#include "army.h"
#include "artifact_properties.h"
#include "enum_operators.h"
#include "hero_portrait.h"
#include "map_header.h"
#include "object_registration.h"
#include "owned_adv_object.h"
#include "owned_array.h"
#include "player_setup.h"
#include "progress_handler.h"
#include "abstract_script_action.h"
#include "spell_properties.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	int const k_map_progress = 500000; // each of the big parts of the map counts as much as this many bytes

	struct t_object_position
	{
		t_object_position(t_adventure_object* new_object, t_level_map_point_2d const& new_position)
		{
			object = new_object;
			position = new_position;
		}

		t_counted_ptr<t_adventure_object> object;
		t_level_map_point_2d              position;
	};

	typedef std::list<t_object_position> t_object_position_list;

	VA(0x004cab00, 0x30)
	int get_tile_version_from_map_version(int version)
	{
		if (version >= 26)
			return 4;
		if (version >= 19)
			return 3;
		if (version >= 8)
			return 2;
		if (version >= 6)
			return 1;
		return 0;
	}

	// Of the saved games before the events had a version of their own.
	VA(0x004cab30, 0x19c)
	bool read_old_timed_event(std::streambuf& stream, int version, t_global_timed_event& event)
	{
		int first_day = get<unsigned short>(stream);
		int interval = get<unsigned short>(stream);

		if (version >= 1)
		{
			get<bool>(stream);
			get<bool>(stream);
		}

		t_counted_ptr<t_abstract_script_action> script = t_abstract_script_action::reconstruct(stream, version);

		if (!script)
			return false;
		event.set_first_occurrence(first_day);
		event.set_recurrence_interval(interval);
		event.set_script(script);
		return true;
	}

	// The artifacts that a map is too old to know. Nobody has found them yet.
	VA(0x004cacd0, 0x8)
	void handle_used_artifacts(t_artifact_type artifact, bool& value)
	{
		value = false;
	}

	VA(0x004cace0, 0x36)
	void handle_allowed_artifacts(t_artifact_type artifact, bool& value)
	{
		value = !is_cut(artifact) && allowed_by_default(artifact);
	}
}

namespace
{
	VA(0x004ced20, 0x46f)
	bool read_objects(std::streambuf& stream, t_object_position_list& objects, t_progress_handler* handler, int version)
	{
		int                  count = get<int>(stream);
		t_level_map_point_2d position;
		std::string          name;
		int                  progress;

		handler->increment(4);
		if (count > 0)
			progress = k_map_progress / count;
		while (count-- != 0)
		{
			t_counted_ptr<t_adventure_object> object;

			position.row = get<int>(stream);
			position.column = get<int>(stream);
			position.level = get<int>(stream);

			bool is_army = get<unsigned char>(stream) != 0;

			handler->increment(progress);
			if (!is_army)
			{
				if (!read_string16(stream, name))
					return false;

				t_counted_ptr<t_stationary_adventure_object> stationary_object;

				stationary_object = create_adv_object(name);
				if (version >= 14)
				{
					t_qualified_adv_object_type type;

					if (!read(stream, type))
						return false;
					if (stationary_object->get_type() != type)
						return false;
				}
				object = stationary_object.get();
			}
			else
			{
				if (version < 5)
				{
					if (!read_string16(stream, name))
						return false;
					if (version >= 4)
						get<short>(stream);
					continue;
				}
				object = new t_army;
			}
			if (version >= 4 && !object->read_from_map(stream, handler))
				return false;
			objects.push_back(t_object_position(object.get(), position));
		}
		return true;
	}
}

VA(0x004cf1c0, 0x277)
void t_adventure_map::read_heights(std::streambuf& stream, t_progress_handler* handler)
{
	int                         size = m_tiles.get_size();
	int                         level_count = m_tiles.get_levels();
	t_isometric_vertex_map<int> heights(size, 32, level_count, 0);
	t_level_map_point_2d        point;

	for (point.level = 0; point.level < level_count; point.level++)
	{
		for (point.row = 0; point.row < size + 1; point.row++)
		{
			int start = get_vertex_row_start(point.row);
			int end = get_vertex_row_end(point.row);

			for (point.column = start; point.column < end; point.column++)
				heights.get(point) = get<unsigned char>(stream);
			handler->increment(end - start);
		}
	}
	apply_height_map(heights);

	t_level_map_point_2d vertex_point;

	for (vertex_point.level = 0; vertex_point.level < level_count; vertex_point.level++)
	{
		for (vertex_point.row = 0; vertex_point.row < size + 1; vertex_point.row++)
		{
			int start = get_vertex_row_start(vertex_point.row);
			int end = get_vertex_row_end(vertex_point.row);

			for (vertex_point.column = start; vertex_point.column < end; vertex_point.column++)
			{
				t_adventure_tile_vertex& vertex = m_vertices.get(vertex_point);

				vertex.set_bridge_height(vertex.get_height());
			}
		}
	}
}

VA(0x004cfa90, 0x260)
bool t_adventure_map::read_timed_events_from_map(std::streambuf& stream, t_map_header const& header)
{
	int                  count = get<unsigned short>(stream);
	t_timed_event_vector events;

	events.reserve(count);
	while (count > 0)
	{
		t_counted_ptr<t_global_timed_event> event = new t_global_timed_event;

		if (!event->read_from_map(stream))
			return false;
		events.push_back(event);
		count--;
	}
	m_timed_events.swap(events);
	return true;
}

VA(0x004cfcf0, 0x23d)
bool t_adventure_map::read_triggerable_events_from_map(std::streambuf& stream, t_map_header const& header)
{
	int                        count = get<unsigned short>(stream);
	t_triggerable_event_vector events;

	events.reserve(count);
	while (count > 0)
	{
		t_counted_ptr<t_global_triggerable_event> event = new t_global_triggerable_event;

		if (!event->read_from_map(stream))
			return false;
		events.push_back(event);
		count--;
	}
	m_triggerable_events.swap(events);
	return true;
}

VA(0x004cff50, 0x23d)
bool t_adventure_map::read_continuous_events_from_map(std::streambuf& stream, t_map_header const& header)
{
	int                       count = get<unsigned short>(stream);
	t_continuous_event_vector events;

	events.reserve(count);
	while (count > 0)
	{
		t_counted_ptr<t_global_continuous_event> event = new t_global_continuous_event;

		if (!event->read_from_map(stream))
			return false;
		events.push_back(event);
		count--;
	}
	m_continuous_events.swap(events);
	return true;
}

VA(0x004d0200, 0x280)
bool t_adventure_map::read_placed_events_from_map(std::streambuf& stream, t_map_header const& header)
{
	if (header.version < 12)
		return true;

	int                   count = get<unsigned short>(stream);
	t_placed_event_vector events;

	events.reserve(count);
	while (count > 0)
	{
		t_counted_ptr<t_global_placed_event> event = new t_global_placed_event;

		if (!event->read_from_map(stream))
			return false;
		events.push_back(event);
		count--;
	}
	m_placed_events.swap(events);
	return true;
}

VA(0x004d0530, 0x215)
bool t_adventure_map::read_player_data_body_from_map(std::streambuf& stream, t_map_header const& header)
{
	if (header.version >= 16)
	{
		int count = header.player_count;

		while (count != 0)
		{
			t_player_color color = static_cast<t_player_color>(get<unsigned char>(stream));
			int            number = 0;

			while (number < m_players.size() && m_players[number]->get_color() != color)
				number++;
			if (number >= m_players.size())
				return false;
			if (get<bool>(stream))
			{
				unsigned short max_level = get<unsigned short>(stream);

				m_players[number]->set_max_level(max_level);
			}
			else
				m_players[number]->clear_max_level();
			if (header.version < 23)
				m_players[number]->set_ai_importance(k_ai_importance_normal);
			else
				m_players[number]->set_ai_importance(static_cast<t_ai_importance>(get<unsigned char>(stream)));
			count--;
		}
	}
	return true;
}

VA(0x004d0750, 0x1c4)
bool t_adventure_map::read_allowed_artifacts_from_map(std::streambuf& stream, t_map_header const& header)
{
	bool is_changed = false;

	if (header.version >= 18)
		is_changed = get<unsigned char>(stream) != 0;
	if (is_changed)
	{
		if (!m_allowed_artifacts.read(stream, function_2_handler(handle_allowed_artifacts)))
			return false;
	}
	else
	{
		for (t_artifact_type artifact = t_artifact_type(0); artifact < k_artifact_type_count; enum_incr(artifact))
			m_allowed_artifacts.set(artifact, !is_cut(artifact) && allowed_by_default(artifact));
	}
	return true;
}

VA(0x004d0920, 0x2ed)
bool t_adventure_map::read_allowed_heroes_from_map(std::streambuf& stream, t_map_header const& header)
{
	bool is_changed = false;

	if (header.version >= 18)
		is_changed = get<unsigned char>(stream) != 0;
	if (is_changed)
	{
		if (!m_allowed_heroes.read(stream))
			return false;
	}
	else
		m_allowed_heroes.clear();
	if (m_allowed_heroes.size() < get_hero_portrait_count())
	{
		m_allowed_heroes.reserve(get_hero_portrait_count());
		while (m_allowed_heroes.size() < get_hero_portrait_count())
			m_allowed_heroes.push_back(hero_allowed_by_default(m_allowed_heroes.size()));
	}
	else if (m_allowed_heroes.size() > get_hero_portrait_count())
		return false;
	m_default_heroes.set_allowed_portrait_list(m_allowed_heroes);
	return true;
}

VA(0x004d0c10, 0x2f3)
bool t_adventure_map::read_allowed_spells_from_map(std::streambuf& stream, t_map_header const& header)
{
	int  spell;
	bool is_changed = false;

	if (header.version >= 18)
		is_changed = get<unsigned char>(stream) != 0;
	if (is_changed)
	{
		unsigned short count = get<unsigned short>(stream);

		if (count > m_allowed_spells.size())
			return false;

		unsigned short               size = (count + 7) / 8;
		t_owned_array<unsigned char> data(new unsigned char[size]);

		if (!::read(stream, data.get(), size))
			return false;
		for (spell = 0; spell < count; spell++)
			m_allowed_spells.set(spell, data[spell / 8] >> spell % 8 & 1);
	}
	else
		spell = 0;
	for (; spell < m_allowed_spells.size(); spell++)
		m_allowed_spells.set(spell, is_teachable(static_cast<t_spell>(spell)));
	return true;
}

VA(0x004d1080, 0x24f)
bool t_adventure_map::read_cut_scene_info_from_map(std::streambuf& stream, t_map_header const& header)
{
	if (header.version >= 24)
	{
		m_prologue = header.prologue;
		m_epilogue = header.epilogue;
	}
	else if (header.version >= 21)
	{
		if (get<bool>(stream) && !m_prologue.read(stream))
			return false;
		if (get<bool>(stream) && !m_epilogue.read(stream))
			return false;
	}
	else
	{
		m_prologue = t_scenario_cut_scene_info();
		m_epilogue = t_scenario_cut_scene_info();
	}
	return true;
}
