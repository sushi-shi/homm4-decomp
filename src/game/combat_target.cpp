#include "precompiled.h"
#include "combat_target.h"
#include "battlefield.h"
#include "streambuf_map_point_2d.h"

VA(0x00624d00, 0x33)
t_combat_target::t_combat_target(t_combat_creature* creature) : m_creature(creature), m_type(k_combat_target_creature)
{
	if (m_creature == NULL)
		m_type = k_combat_target_none;
}

VA(0x00624d40, 0xda)
t_combat_target::t_combat_target(t_abstract_combat_object* object)
{
	t_combat_creature* creature = dynamic_cast<t_combat_creature*>(object);

	if (creature != NULL)
	{
		m_type = k_combat_target_creature;
		m_creature = creature;
		return;
	}

	t_stationary_combat_object* stationary_object = dynamic_cast<t_stationary_combat_object*>(object);

	if (stationary_object != NULL)
	{
		m_type = k_combat_target_object;
		m_object = stationary_object;
		return;
	}
	m_type = k_combat_target_none;
}

VA(0x00624e20, 0x68)
t_combat_target::~t_combat_target()
{
}

VA(0x00624e90, 0x15)
t_abstract_combat_object* t_combat_target::get_object() const
{
	switch (m_type)
	{
	case k_combat_target_creature:
		return m_creature;
	case k_combat_target_object:
		return m_object;
	}
	return NULL;
}

VA(0x00624eb0, 0x21d)
bool t_combat_target::read(std::streambuf& stream, t_battlefield& battlefield)
{
	m_type = static_cast<t_combat_target_type>(get<unsigned char>(stream));
	if (m_type < 0 || m_type >= k_combat_target_type_count)
		return false;
	switch (m_type)
	{
	case k_combat_target_position:
		stream >> m_position;
		break;
	case k_combat_target_creature:
		m_creature = battlefield.get_creature(get<unsigned long>(stream));
		if (m_creature == NULL)
			return false;
		break;
	case k_combat_target_object:
		m_object = battlefield.get_stationary_object(get<unsigned long>(stream));
		if (m_object == NULL)
			return false;
		break;
	}
	return true;
}

VA(0x006250d0, 0x12e)
bool t_combat_target::write(std::streambuf& stream) const
{
	put<unsigned char>(stream, m_type);
	switch (m_type)
	{
	case k_combat_target_position:
		stream << m_position;
		break;
	case k_combat_target_creature:
		put<unsigned long>(stream, m_creature->get_battlefield_id());
		break;
	case k_combat_target_object:
		put<unsigned long>(stream, m_object->get_id());
		break;
	}
	return true;
}
