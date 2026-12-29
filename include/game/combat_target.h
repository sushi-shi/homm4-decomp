// What an attack or a spell is aimed at: a creature, an object of the battlefield or a cell. The
// players of a network game send each other lists of them.
#ifndef COMBAT_TARGET_H
#define COMBAT_TARGET_H

#include <list>
#include <streambuf>

#include "abstract_combat_object.h"
#include "combat_creature.h"
#include "counted_ptr.h"
#include "map_point_2d.h"
#include "stationary_combat_object.h"

class t_battlefield;

enum t_combat_target_type
{
	k_combat_target_none,
	k_combat_target_position,
	k_combat_target_creature,
	k_combat_target_object,
	k_combat_target_type_count
};

class t_combat_target
{
public:
	t_combat_target()
		: m_type(k_combat_target_none)
	{
	}
	t_combat_target(t_combat_creature* creature);
	t_combat_target(t_counted_ptr<t_combat_creature> creature)
		: m_creature(creature), m_type(k_combat_target_creature)
	{
		if (m_creature == NULL)
			m_type = k_combat_target_none;
	}
	t_combat_target(t_abstract_combat_object* object);
	t_combat_target(t_map_point_2d const& position)
		: m_position(position), m_type(k_combat_target_position)
	{
	}
	~t_combat_target();

	t_counted_ptr<t_combat_creature> get_creature() const
	{
		return m_creature;
	}
	t_abstract_combat_object* get_object() const; // NULL for a cell
	t_map_point_2d const*     get_position() const // NULL for a creature or an object
	{
		return m_type == k_combat_target_position ? &m_position : NULL;
	}
	t_combat_target_type get_type() const
	{
		return m_type;
	}
	bool read(std::streambuf& stream, t_battlefield& battlefield); // false if there is no such target
	bool write(std::streambuf& stream) const;

private:
	t_counted_ptr<t_combat_creature>          m_creature;
	t_counted_ptr<t_stationary_combat_object> m_object;
	t_map_point_2d                            m_position;
	t_combat_target_type                      m_type;
}; // SIZE(t_combat_target, 0x14)

typedef std::list<t_combat_target> t_combat_target_list;

#endif
