#include "precompiled.h"
#include "caravan.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "adventure_object_global_id.h"
#include "owned_adv_object.h"
#include "stationary_adventure_object.h"
#include "streambuf_operators.h"
#include "town.h"

static unsigned short const k_caravan_version_with_id = 3;
static unsigned short const k_caravan_version = k_caravan_version_with_id;

static unsigned long const k_no_caravan_id = 0; // the map counts from 1; the name is ours

VA(0x005b7990, 0x1dd)
t_caravan::t_caravan(t_adventure_map* map, int arrival_day, t_adventure_object* origin, t_counted_ptr<t_town> destination,
                     int owner_number)
	: m_arrival_day(arrival_day), m_destination(destination), m_id(k_no_caravan_id), m_map(map),
	  m_origin_name(origin != NULL ? origin->get_name() : ""), m_owner_number(owner_number)
{
}

VA(0x005b7c70, 0x1f)
void t_caravan::assign_id()
{
	if (m_id == k_no_caravan_id)
		m_id = m_map->get_new_caravan_id();
}

VA(0x005b7c90, 0x1ee)
bool t_caravan::add_caravan_to_army(t_creature_array& army)
{
	t_creature_array* source = this;

	for (int pass = 0; pass < 2 && !source->empty(); pass++)
	{
		for (int i = 0; i < k_size; i++)
		{
			if ((*source)[i].get_number() == 0)
				continue;

			int slot;

			if (army[i].can_add((*source)[i]))
				slot = i;
			else
			{
				slot = 0;
				while (slot < k_size && !army[slot].can_add((*source)[i]))
					slot++;
				if (slot == k_size)
					continue;
			}

			t_counted_ptr<t_creature_stack> stack = new t_creature_stack;

			source->swap(stack, i);
			army.add(stack, slot);
		}
		if (source->empty())
		{
			m_map->record_update_event(this);
			return true;
		}
		if (pass == 0)
			army.consolidate();
	}
	m_map->record_update_event(this);
	return false;
}

VA(0x005b7e80, 0x5)
unsigned short t_caravan::get_caravan_version()
{
	return k_caravan_version;
}

VA(0x005b7e90, 0x4)
t_adventure_map* t_caravan::get_map() const
{
	return m_map;
}

VA(0x005b7ea0, 0x60)
bool t_caravan::has_arrived() const
{
	int                day;
	int                player_number;
	t_adventure_frame* frame = NULL;

	if (m_map->get_map_window() != NULL)
		frame = m_map->get_map_window()->get_frame();
	if (frame != NULL)
	{
		day = frame->get_displayed_day();
		player_number = frame->get_displayed_player_number();
	}
	else
	{
		day = m_map->get_day();
		player_number = m_map->get_current_player_number();
	}
	return m_arrival_day < day || (m_arrival_day == day && m_owner_number <= player_number);
}

VA(0x005b7f00, 0x18)
void t_caravan::process_new_day()
{
	t_creature_array::process_new_day(false);
	m_map->record_update_event(this);
}

// Reads a caravan from a saved game. Version 0 has the cells of the destination and of the
// origin: the destination is the town with a trigger on the first cell, and the name of the
// origin comes from an object on the second, a town before any object with an owner and that
// before any other. Later versions have the id of the town and the name itself. Before
// version 2 the creatures are in their format of version 1, and before version 3 the caravan
// gets a new number.
VA(0x005b7f20, 0x501)
bool t_caravan::read(std::streambuf& stream, unsigned short version)
{
	if (version > k_caravan_version)
		return false;
	if (version < 2)
	{
		if (!t_creature_array::read_version(stream, 1))
			return false;
	}
	else if (!t_creature_array::read(stream))
		return false;
	m_arrival_day = get<int>(stream);
	m_owner_number = get<unsigned char>(stream);
	if (version == 0)
	{
		t_level_map_point_2d map_point;

		map_point.row = get<int>(stream);
		map_point.column = get<int>(stream);
		map_point.level = get<unsigned char>(stream);

		t_adventure_tile const* tile = &m_map->get_adv_tile(t_level_map_point_2d(map_point));
		int const*              trigger;

		for (trigger = tile->triggers_begin(false); m_destination.get() == NULL && trigger != tile->triggers_end(false); ++trigger)
		{
			t_abstract_adv_object* object = &m_map->get_object(*trigger);
			t_town*                town = dynamic_cast<t_town*>(object);

			if (town != NULL)
				m_destination = town;
		}
		if (m_destination.get() == NULL)
			return false;

		t_adventure_object* origin = NULL;

		map_point.row = get<int>(stream);
		map_point.column = get<int>(stream);
		map_point.level = get<unsigned char>(stream);

		tile = &m_map->get_adv_tile(t_level_map_point_2d(map_point));

		bool is_town = false;
		bool is_owned = false;

		for (trigger = tile->triggers_begin(false); !is_town && trigger != tile->triggers_end(false); ++trigger)
		{
			t_abstract_adv_object* object = &m_map->get_object(*trigger);

			if (t_town* town = dynamic_cast<t_town*>(object))
			{
				origin = town;
				is_town = true;
			}
			else if (!is_owned)
			{
				if (t_owned_adv_object* owned = dynamic_cast<t_owned_adv_object*>(object))
				{
					origin = owned;
					is_owned = true;
				}
				else if (origin == NULL)
				{
					t_stationary_adventure_object* stationary = dynamic_cast<t_stationary_adventure_object*>(object);

					if (stationary != NULL)
						origin = stationary;
				}
			}
		}
		if (origin == NULL)
			return false;
		m_origin_name = origin->get_name();
	}
	else
	{
		unsigned int id = read_adventure_global_id(stream);

		m_destination = dynamic_cast<t_town*>(m_map->get_object_by_global_id(id));
		if (m_destination.get() == NULL)
			return false;
		if (!read_string16(stream, m_origin_name))
			return false;
	}
	if (version < k_caravan_version_with_id)
		m_id = m_map->get_new_caravan_id();
	else
		m_id = get<unsigned long>(stream);
	return true;
}

VA(0x005b8430, 0x110)
bool t_caravan::write(std::streambuf& stream) const
{
	if (!t_creature_array::write(stream))
		return false;
	put<int>(stream, m_arrival_day);
	put<unsigned char>(stream, m_owner_number);
	write_adventure_global_id(stream, m_destination->get_global_id());
	if (!write_string16(stream, m_origin_name))
		return false;
	put(stream, m_id);
	return true;
}
