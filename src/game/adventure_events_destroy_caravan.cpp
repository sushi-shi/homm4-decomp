#include "precompiled.h"

#include "adventure_events_destroy_caravan.h"

#include "adventure_map.h"
#include "caravan.h"
#include "caravan_set.h"
#include "game_time.h"
#include "player.h"
#include "streambuf_operators.h"
#include "tile_size.h"
#include "town.h"
#include "va.h"

namespace
{
	int const k_block_size = 200;
}

VA(0x0049a190, 0xb2)
t_adventure_events_destroy_caravan::t_adventure_events_destroy_caravan()
	: t_adventure_event_base(k_adventure_event_destroy_caravan)
{
	m_caravan = new t_memory_buffer_counted(k_block_size);
}

VA(0x0049a270, 0xef)
t_adventure_events_destroy_caravan::t_adventure_events_destroy_caravan(t_caravan* caravan)
	: t_adventure_event_base(k_adventure_event_destroy_caravan)
{
	m_caravan_id = caravan->get_id();
	m_caravan_version = t_caravan::get_caravan_version();
	m_caravan = new t_memory_buffer_counted(k_block_size);
	caravan->write(*m_caravan);
	m_caravan->compact();
}

VA(0x0049a360, 0x77)
t_adventure_events_destroy_caravan::~t_adventure_events_destroy_caravan()
{
}

VA(0x0049a3e0, 0xda)
void t_adventure_events_destroy_caravan::execute_event(t_adventure_map* map, t_saved_game_header const& header)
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

		map->remove_caravan(caravan);
		caravan->get_owner()->remove(caravan);
		m_end_time = get_time();
	}
}

VA(0x0049a4c0, 0xf5)
void t_adventure_events_destroy_caravan::undo_event(t_adventure_map* map, t_saved_game_header const& header)
{
	t_counted_ptr<t_caravan> caravan = new t_caravan(map, -1, 0, t_counted_ptr<t_town>(0), -1);

	caravan->read(*m_caravan, m_caravan_version);
	caravan->read_postplacement(*map);
	map->add_caravan(caravan);
	caravan->get_owner()->add(caravan);
}

VA(0x0049a5c0, 0xa6)
bool t_adventure_events_destroy_caravan::read(std::streambuf& stream, int version)
{
	if (!m_caravan->read(stream))
		return false;
	m_caravan_id = get<unsigned long>(stream);
	m_caravan_version = get<unsigned short>(stream);
	return t_adventure_event_base::read(stream, version);
}

VA(0x0049a670, 0x8f)
bool t_adventure_events_destroy_caravan::write(std::streambuf& stream)
{
	if (!m_caravan->write(stream))
		return false;
	put(stream, m_caravan_id);
	put(stream, m_caravan_version);
	return t_adventure_event_base::write(stream);
}
