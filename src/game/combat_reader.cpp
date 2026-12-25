// Read and write the objects of a saved combat.
#include "precompiled.h"
#include "combat_reader.h"

#include "battlefield_size.h"
#include "castle_gate.h"
#include "combat_creature.h"
#include "combat_label.h"
#include "combat_object_registration.h"
#include "compound_object.h"
#include "compound_object_model.h"
#include "quicksand.h"
#include "stationary_combat_object.h"
#include "streambuf_operators.h"
#include "va.h"

#include <assert.h>

static t_combat_object_registration<t_castle_gate>              g_castle_gate_registration(k_combat_object_castle_gate);
static t_combat_object_registration<t_combat_creature>          g_creature_registration(k_combat_object_creature);
static t_combat_object_registration<t_combat_label>             g_label_registration(k_combat_object_label);
static t_combat_object_registration<t_compound_object>          g_compound_object_registration(k_combat_object_compound);
static t_combat_object_registration<t_quicksand>                g_quicksand_registration(k_combat_object_quicksand);
static t_combat_object_registration<t_stationary_combat_object> g_stationary_registration(k_combat_object_stationary);

// Folded with t_direct_sound_wrapper_base::~t_direct_sound_wrapper_base.
t_combat_saveable_object::~t_combat_saveable_object()
{
}

VA(0x0060f4f0, 0x17e)
t_combat_saveable_object* t_combat_reader::read_object()
{
	int                       index = get<unsigned long>(m_stream);
	int                       type;
	t_combat_saveable_object* result;

	if (index == 0)
		return 0;
	index--;
	if (index < m_objects.size())
		return m_objects[index];
	assert(index == m_objects.size());
	if (index != m_objects.size())
		return 0;
	type = get<short>(m_stream);
	if (type < 0 || type >= k_combat_object_type_count)
		return 0;
	result = create_combat_object(m_battlefield, t_combat_object_type(type));
	if (result == 0)
		return 0;
	m_objects.push_back(result);
	result->read(*this);
	return result;
}

VA(0x0060f670, 0x1d)
t_abstract_combat_object* t_combat_reader::read_abstract_object()
{
	return dynamic_cast<t_abstract_combat_object*>(read_object());
}

VA(0x0060f690, 0x1d)
t_attackable_obstacle* t_combat_reader::read_attackable_obstacle()
{
	return dynamic_cast<t_attackable_obstacle*>(read_object());
}

VA(0x0060f6b0, 0x1d)
t_combat_label* t_combat_reader::read_label()
{
	return dynamic_cast<t_combat_label*>(read_object());
}

VA(0x0060f6d0, 0x1d)
t_compound_object* t_combat_reader::read_compound_object()
{
	return dynamic_cast<t_compound_object*>(read_object());
}

VA(0x0060f6f0, 0x1d)
t_combat_creature* t_combat_reader::read_creature()
{
	return dynamic_cast<t_combat_creature*>(read_object());
}

VA(0x0060f710, 0x1d)
t_castle_gate* t_combat_reader::read_gate()
{
	return dynamic_cast<t_castle_gate*>(read_object());
}

// Dead in retail (never called).
t_object_segment* t_combat_reader::read_segment()
{
	return dynamic_cast<t_object_segment*>(read_object());
}

VA(0x0060f730, 0x1d)
t_stationary_combat_object* t_combat_reader::read_stationary_object()
{
	return dynamic_cast<t_stationary_combat_object*>(read_object());
}

VA(0x0060f750, 0x250)
bool t_combat_writer::write(t_combat_saveable_object const* object)
{
	if (object == 0)
	{
		put<unsigned long>(m_stream, 0);
		return true;
	}

	t_counted_const_ptr<t_combat_saveable_object>                          pointer = object;
	std::map<t_counted_const_ptr<t_combat_saveable_object>, int>::iterator position;

	position = m_objects.find(pointer);
	if (position == m_objects.end())
	{
		int index = m_objects.size() + 1;

		m_objects.insert(std::make_pair(pointer, index));
		put<unsigned long>(m_stream, index);
		put<short>(m_stream, object->get_object_type());
		return object->write(*this);
	}
	put<unsigned long>(m_stream, position->second);
	return true;
}
