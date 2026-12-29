#include "precompiled.h"

#include "adventure_events_update.h"

#include "adventure_event_functions.h"
#include "adventure_map.h"
#include "game_time.h"
#include "streambuf_operators.h"
#include "tile_size.h"

namespace
{
	// How long a new model is shown longer than any other change.
	//
	// Evidence: the game reads m_has_new_model in execute_event and does the same with either
	// value, so this is 0. The name is ours.
	int const k_new_model_duration = 0;
}

VA(0x0049da40, 0x109)
t_adventure_event_update::t_adventure_event_update()
	: t_adventure_event_base(k_adventure_event_update)
{
	m_old_state = new t_memory_buffer_counted(0);
	m_new_state = new t_memory_buffer_counted(0);
}

VA(0x0049dc00, 0x167)
t_adventure_event_update::t_adventure_event_update(t_adventure_object* object, t_level_map_point_2d position,
                                                   t_counted_ptr<t_memory_buffer_counted> old_state, bool has_new_model)
	: t_adventure_event_base(k_adventure_event_update)
{
	m_object_id = object->get_global_id();
	m_old_state = old_state->clone();
	m_new_state = t_adventure_event_functions::create_state_cahce_buffer(object);
	m_position = position;
	m_has_new_model = has_new_model;
}

VA(0x0049dd70, 0x3f)
void t_adventure_event_update::execute_event(t_adventure_map* map, t_saved_game_header const& header)
{
	t_adventure_object* object = map->get_adventure_object_with_gid(m_object_id);

	if (object == NULL)
		return;
	t_adventure_event_functions::read_object_from_state_cache(object, m_new_state);
	if (m_has_new_model)
		m_end_time = get_time() + k_new_model_duration;
	else
		m_end_time = get_time();
}

VA(0x0049ddb0, 0x34)
void t_adventure_event_update::undo_event(t_adventure_map* map, t_saved_game_header const& header)
{
	t_adventure_object* object = map->get_adventure_object_with_gid(m_object_id);

	if (object == NULL)
		return;
	t_adventure_event_functions::read_object_from_state_cache(object, m_old_state);
}

VA(0x0049ddf0, 0x67)
bool t_adventure_event_update::is_unchanged() const
{
	if (m_old_state.get() == NULL)
		return m_new_state.get() == NULL;
	if (m_new_state.get() == NULL)
		return false;
	return *m_old_state == *m_new_state;
}

VA(0x0049de60, 0x123)
bool t_adventure_event_update::read(std::streambuf& stream, int version)
{
	m_old_state->clear_buffer();
	m_new_state->clear_buffer();

	int has_old_state = get<unsigned long>(stream);

	if (has_old_state != 0)
		m_old_state->read(stream);

	int has_new_state = get<unsigned long>(stream);

	if (has_new_state != 0)
		m_new_state->read(stream);
	if (version < k_saved_game_version_with_new_model_flag)
		m_has_new_model = true;
	else
		m_has_new_model = get<bool>(stream);
	return t_adventure_event_base::read(stream, version);
}

VA(0x0049df90, 0x169)
bool t_adventure_event_update::write(std::streambuf& stream)
{
	if (m_old_state.get() != NULL)
	{
		put<unsigned long>(stream, 1);
		m_old_state->write(stream);
	}
	else
		put<unsigned long>(stream, 0);
	if (m_new_state.get() != NULL)
	{
		put<unsigned long>(stream, 1);
		m_new_state->write(stream);
	}
	else
		put<unsigned long>(stream, 0);
	put(stream, m_has_new_model);
	return t_adventure_event_base::write(stream);
}
