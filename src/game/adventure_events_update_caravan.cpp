#include "precompiled.h"

#include "adventure_events_update_caravan.h"

#include "adventure_map.h"
#include "caravan.h"
#include "caravan_set.h"
#include "game_time.h"
#include "streambuf_operators.h"
#include "tile_size.h"
#include "town.h"
#include "va.h"

namespace
{
	int const k_block_size = 200;
}

VA(0x0049e1b0, 0x110)
t_adventure_event_update_caravan::t_adventure_event_update_caravan()
	: t_adventure_event_base(k_adventure_event_update_caravan)
{
	m_new_state = new t_memory_buffer_counted(k_block_size);
	m_old_state = new t_memory_buffer_counted(k_block_size);
}

VA(0x0049e2e0, 0x188)
t_adventure_event_update_caravan::t_adventure_event_update_caravan(t_caravan* caravan,
                                                                   t_counted_ptr<t_memory_buffer_counted> old_state,
                                                                   unsigned short old_version)
	: t_adventure_event_base(k_adventure_event_update_caravan)
{
	m_new_state = new t_memory_buffer_counted(k_block_size);
	m_old_state = old_state->clone();
	m_old_version = old_version;
	m_caravan_id = caravan->get_id();
	m_new_version = t_caravan::get_caravan_version();
	caravan->write(*m_new_state);
	m_old_state->compact();
	m_new_state->compact();
}

VA(0x0049e470, 0x92)
t_adventure_event_update_caravan::~t_adventure_event_update_caravan()
{
}

VA(0x0049e510, 0x107)
void t_adventure_event_update_caravan::execute_event(t_adventure_map* map, t_saved_game_header const& header)
{
	t_caravan_set const&          caravans = map->get_caravans();
	t_caravan_set::const_iterator position;

	for (position = caravans.begin(); position != caravans.end(); ++position)
	{
		if ((*position)->get_id() == m_caravan_id)
			break;
	}
	if (position != caravans.end())
	{
		t_counted_ptr<t_caravan> caravan = *position;

		if (!caravan->read(*m_new_state, m_new_version))
			return;
		caravan->read_postplacement(*map);
		m_end_time = get_time();
	}
}

VA(0x0049e620, 0xff)
void t_adventure_event_update_caravan::undo_event(t_adventure_map* map, t_saved_game_header const& header)
{
	t_caravan_set const&          caravans = map->get_caravans();
	t_caravan_set::const_iterator position;

	for (position = caravans.begin(); position != caravans.end(); ++position)
	{
		if ((*position)->get_id() == m_caravan_id)
			break;
	}
	if (position != caravans.end())
	{
		t_counted_ptr<t_caravan> caravan = *position;

		if (!caravan->read(*m_old_state, m_old_version))
			return;
		caravan->read_postplacement(*map);
	}
}

VA(0x0049e720, 0x67)
bool t_adventure_event_update_caravan::is_unchanged() const
{
	if (m_new_state.get() == 0)
		return m_old_state.get() == 0;
	if (m_old_state.get() == 0)
		return false;
	return *m_old_state == *m_new_state;
}

VA(0x0049e790, 0xfc)
bool t_adventure_event_update_caravan::read(std::streambuf& stream, int version)
{
	if (!m_new_state->read(stream) || !m_old_state->read(stream))
		return false;
	m_caravan_id = get<unsigned long>(stream);
	m_new_version = get<unsigned short>(stream);
	m_old_version = get<unsigned short>(stream);
	return t_adventure_event_base::read(stream, version);
}

VA(0x0049e890, 0xdb)
bool t_adventure_event_update_caravan::write(std::streambuf& stream)
{
	if (!m_new_state->write(stream) || !m_old_state->write(stream))
		return false;
	put(stream, m_caravan_id);
	put(stream, m_new_version);
	put(stream, m_old_version);
	return t_adventure_event_base::write(stream);
}
