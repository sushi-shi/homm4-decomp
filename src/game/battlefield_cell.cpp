#include "precompiled.h"

#include "battlefield_cell.h"

#include "abstract_tile.h"
#include "battlefield_size.h"
#include "combat_creature.h"
#include "stationary_combat_object.h"
#include "streambuf_operators.h"
#include "terrain_subtype.h"

#include <assert.h>

VA(0x00583880, 0x85)
t_battlefield_cell::t_battlefield_cell()
	: m_terrain_type(k_terrain_grass), m_terrain_subtype(k_grass_dry)
{
	m_has_brush = false;
	m_is_quicksand = false;
	m_is_forbidden = false;
	m_has_no_grid = false;
	m_is_obstacle_allowed = true;
	m_is_obscured = false;
	m_has_gate = false;
}

VA(0x00583910, 0xd9)
void t_battlefield_cell::add_threat(t_combat_creature* creature)
{
	t_combat_creature_list::iterator position;

	for (position = m_threats.begin(); position != m_threats.end(); position++)
	{
		if (position->get() == creature)
			return;
	}
	m_threats.push_back(creature);
}

VA(0x005839f0, 0x4d)
void t_battlefield_cell::remove_threat(t_combat_creature* creature)
{
	t_combat_creature_list::iterator position;

	for (position = m_threats.begin(); position != m_threats.end(); position++)
	{
		if (position->get() == creature)
		{
			m_threats.erase(position);
			return;
		}
	}
}

// Retail bug: is_obscured is never taken back. The cells of a gate that has been destroyed, and
// those of a tree that was cleared away before the combat, go on halving the damage of shots across
// them, although nothing is left there to hide behind.
VA(0x00583a40, 0x52)
void t_battlefield_cell::update_obstacles()
{
	t_combat_object_list::iterator position;

	m_is_quicksand = false;
	m_has_brush = false;
	for (position = m_objects.begin(); position != m_objects.end(); position++)
	{
		if ((*position)->is_quicksand())
			m_is_quicksand = true;
		if ((*position)->hinders_movement())
			m_has_brush = true;
		if ((*position)->obscures_vision())
			m_is_obscured = true;
	}
}

VA(0x00583aa0, 0x1d)
void t_battlefield_cell::set_terrain_type(t_terrain_type type, int subtype)
{
	assert(type >= 0 && type < k_terrain_count);
	assert(subtype >= 0 && subtype < get_terrain_subtype_count(type));
	m_terrain_type = type;
	m_terrain_subtype = subtype;
}

VA(0x00583ac0, 0xc8)
void t_battlefield_cell::add(t_abstract_combat_object* object)
{
	m_objects.push_back(object);
	update_obstacles();
}

VA(0x00583b90, 0x56)
t_combat_creature* t_battlefield_cell::get_creature() const
{
	t_combat_object_list::const_iterator position;

	for (position = m_objects.begin(); position != m_objects.end(); position++)
	{
		t_combat_creature* creature = dynamic_cast<t_combat_creature*>(position->get());

		if (creature == NULL)
			continue;
		if (creature->get_number() != 0)
			return creature;
	}
	return NULL;
}

VA(0x00583bf0, 0x39)
t_stationary_combat_object* t_battlefield_cell::get_obstacle() const
{
	t_combat_object_list::const_iterator position;

	for (position = m_objects.begin(); position != m_objects.end(); position++)
	{
		t_stationary_combat_object* object = dynamic_cast<t_stationary_combat_object*>(position->get());

		if (object != NULL)
			return object;
	}
	return NULL;
}

VA(0x00583c30, 0x59)
t_stationary_combat_object* t_battlefield_cell::get_obstacle(t_obstacle_type type) const
{
	t_combat_object_list::const_iterator position;

	for (position = m_objects.begin(); position != m_objects.end(); position++)
	{
		t_stationary_combat_object* object = dynamic_cast<t_stationary_combat_object*>(position->get());

		if (object != NULL && object->get_obstacle_type() == type)
			return object;
	}
	return NULL;
}

VA(0x00583c90, 0x3e)
t_abstract_combat_object* t_battlefield_cell::get_attackable_object() const
{
	t_combat_object_list::const_iterator position;

	for (position = m_objects.begin(); position != m_objects.end(); position++)
	{
		t_abstract_combat_object* object = position->get();

		if (object->get_attackable_object() != NULL && object->can_be_attacked())
			return object;
	}
	return NULL;
}

VA(0x00583cd0, 0x54)
void t_battlefield_cell::remove(t_abstract_combat_object* object)
{
	t_combat_object_list::iterator position;

	for (position = m_objects.begin(); position != m_objects.end(); position++)
	{
		if (position->get() == object)
		{
			m_objects.erase(position);
			update_obstacles();
			return;
		}
	}
}

// Dead in retail (never called).
bool t_battlefield_cell::is_blocked(t_combat_object_base const* object, t_combat_object_base const* other_object) const
{
	t_combat_object_list::const_iterator position;

	if (m_is_forbidden)
		return true;
	for (position = m_objects.begin(); position != m_objects.end(); position++)
	{
		if ((*position)->is_underlay())
			continue;
		if (!(*position)->blocks_movement())
			continue;
		if (position->get() != object && position->get() != other_object)
			return true;
	}
	return false;
}

VA(0x00583d30, 0x5b)
bool t_battlefield_cell::is_blocked(t_combat_object_base const* object) const
{
	t_combat_object_list::const_iterator position;

	if (m_is_forbidden)
		return true;
	for (position = m_objects.begin(); position != m_objects.end(); position++)
	{
		if ((*position)->is_underlay())
			continue;
		if (!(*position)->blocks_movement())
			continue;
		if (position->get() != object)
			return true;
	}
	return false;
}

unsigned short t_battlefield_cell::get_version()
{
	return 1;
}

// Evidence: the asserts are those of the debug build, whose code is equal to this but for the
// version. Which two of is_obscured, has_gate and is_obstacle_allowed the third and fourth ask for
// does not show there: these two are our reading.
VA(0x00583d90, 0x142)
bool t_battlefield_cell::read(std::streambuf& stream, unsigned short version)
{
	if (version > 1)
		return false;
	m_terrain_type = get<signed char>(stream);
	m_terrain_subtype = get<signed char>(stream);
	m_is_forbidden = get<signed char>(stream) != 0;
	if (version >= 1)
		m_has_no_grid = get<signed char>(stream) != 0;
	else
		m_has_no_grid = false;
	assert(!m_has_brush);
	assert(!m_is_quicksand);
	assert(!m_is_obscured);
	assert(!m_has_gate);
	assert(m_objects.empty());
	return true;
}

VA(0x00583ee0, 0xeb)
bool t_battlefield_cell::write(std::streambuf& stream) const
{
	put<signed char>(stream, m_terrain_type);
	put<signed char>(stream, m_terrain_subtype);
	put<signed char>(stream, m_is_forbidden);
	put<signed char>(stream, m_has_no_grid);
	return true;
}

VA(0x00583fd0, 0x6)
t_battlefield_cell_vertex::t_battlefield_cell_vertex()
{
	m_height = 0;
}

VA(0x00583fe0, 0x9)
void t_battlefield_cell_vertex::set_height(int height)
{
	assert(height >= 0 && height < 256);
	m_height = height;
}
