#include "precompiled.h"

#include "adventure_events_base.h"

#include "adventure_event_functions.h"
#include "adventure_event_playback_base.h"
#include "adventure_map.h"
#include "adventure_object_global_id.h"
#include "army.h"
#include "compressed_filter.h"
#include "float_object.h"
#include "game_time.h"
#include "memory_buffer.h"
#include "adv_object_type.h"
#include "saved_game_header.h"
#include "stationary_adventure_object.h"
#include "streambuf_operators.h"
#include "tile_size.h"

namespace
{
	long const k_compression = k_default_compression;
}

namespace t_adventure_event_functions
{
	DATA_AT(0x00a50c68)
	int k_memory_event_buffer_size = 200;

	VA(0x00499020, 0x22d)
	t_counted_ptr<t_memory_buffer_counted> create_event_buffer(t_adventure_object* object)
	{
		assert(object != NULL);

		t_counted_ptr<t_memory_buffer_counted> buffer = new t_memory_buffer_counted(k_memory_event_buffer_size);

		{
			t_deflate_filter    filter(*buffer, k_compression);
			t_saved_game_header header;

			header.version = get_saved_game_version();
			object->get_map()->write_adventure_object(filter, header, object);
			filter.pubsync();
		}
		buffer->pubsync();
		buffer->compact();
		return buffer;
	}

	VA(0x00499360, 0x205)
	t_counted_ptr<t_memory_buffer_counted> create_state_cahce_buffer(t_adventure_object* object)
	{
		assert(object != NULL);

		t_counted_ptr<t_memory_buffer_counted> buffer = new t_memory_buffer_counted(k_memory_event_buffer_size);

		{
			t_deflate_filter    filter(*buffer, k_compression);
			t_saved_game_header header; // Dead in retail (never used)

			object->write_object(filter);
			filter.pubsync();
		}
		buffer->pubsync();
		buffer->compact();
		return buffer;
	}

	VA(0x00499570, 0x300)
	void read_object_from_state_cache(t_adventure_object* object, t_counted_ptr<t_memory_buffer_counted> buffer)
	{
		assert(object != NULL);

		t_inflate_filter stream(*buffer, k_compression);
		int              version = object->get_version();
		t_army*          army = dynamic_cast<t_army*>(object);

		if (army != NULL)
		{
			t_float_object float_object(army);

			army->clear();

			bool is_army = get<bool>(stream); // Dead in retail (never read): the object says it

			army->read(stream, version);
			army->read_postplacement(*army->get_map());
			army->update_state();
			return;
		}

		t_stationary_adventure_object* stationary_object = dynamic_cast<t_stationary_adventure_object*>(object);

		if (stationary_object != NULL)
		{
			t_float_object              float_object(stationary_object);
			t_qualified_adv_object_type type;
			std::string                 model_name;

			bool is_army = get<bool>(stream); // Dead in retail (never read)

			read_string16(stream, model_name);
			if (!read(stream, type))
				return;
			else
			{
				stationary_object->read(stream, type, version);
				stationary_object->read_postplacement(*stationary_object->get_map());
				stationary_object->update_state();
				return;
			}
		}
	}

	VA(0x00499880, 0xff)
	t_adventure_object* create_and_place_adv_object(t_adventure_map* map, t_counted_ptr<t_memory_buffer_counted> buffer,
	                                                t_saved_game_header const& header)
	{
		buffer->reset_for_read();

		t_counted_ptr<t_adventure_object> object;
		t_inflate_filter                  filter(*buffer, k_compression);

		map->read_and_place_adventure_object(filter, header, object);
		return object;
	}
}

VA(0x00499980, 0x77)
t_adventure_event_base::t_adventure_event_base(int type)
{
	m_event_type = type;
	m_event_tick = 0;
	m_global_id = k_no_global_id;
	m_is_finished = false;
	m_player_number = 0;
	m_end_time = 0;
	m_is_valid = true;
	m_playback = NULL;
}

VA(0x00499a70, 0x2e)
bool t_adventure_event_base::attach_event_to_cache(t_adventure_map* map)
{
	t_adventure_object* object = map->get_adventure_object_with_gid(m_global_id);

	if (object == NULL)
		return false;
	map->attach_event_to_state_cache(object, this);
	return true;
}

void t_adventure_event_base::cancel_event()
{
}

void t_adventure_event_base::execute_event(t_adventure_map* map, t_saved_game_header const& header)
{
}

void t_adventure_event_base::undo_event(t_adventure_map* map, t_saved_game_header const& header)
{
}

void t_adventure_event_base::pause()
{
}

void t_adventure_event_base::resume()
{
}

VA(0x00499aa0, 0x16)
bool t_adventure_event_base::finished()
{
	m_is_finished = true;
	if (m_playback != NULL)
		m_playback->adventure_event_finished(this);
	return true;
}

VA(0x00499ac0, 0x4)
bool t_adventure_event_base::is_valid()
{
	return m_is_valid;
}

VA(0x00499ad0, 0x8e)
bool t_adventure_event_base::read(std::streambuf& stream, int version)
{
	m_global_id = read_adventure_global_id(stream);
	m_player_number = get<int>(stream);
	if (version >= k_saved_game_version_with_event_ticks)
		m_event_tick = get<unsigned int>(stream);
	return true;
}

VA(0x00499b60, 0x76)
bool t_adventure_event_base::write(std::streambuf& stream)
{
	write_adventure_global_id(stream, m_global_id);
	put(stream, m_player_number);
	put(stream, m_event_tick);
	return true;
}

VA(0x00499be0, 0x1d)
void t_adventure_event_base::update()
{
	if (m_is_finished)
		return;
	if (m_end_time < get_time())
		finished();
}

// Evidence: the linker kept the equal t_adv_object_flag::get_depth_offset.
int t_adventure_event_base::get_event_type()
{
	return m_event_type;
}

VA(0x00499c00, 0xa)
void t_adventure_event_base::set_playback(t_adventure_event_playback_base* playback)
{
	m_playback = playback;
}
