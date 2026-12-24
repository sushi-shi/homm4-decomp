#include "precompiled.h"

#include "combat_actor_model.h"

#include <assert.h>

#include "battlefield_size.h"
#include "actor_model_functions.h"
#include "actor_sequence.h"
#include "actor_sequence_cache.h"
#include "va.h"

// Dead in retail (never called).
t_combat_actor_model::t_combat_actor_model(t_combat_actor_model const& other)
	: t_actor_model<t_combat_actor_model_definition>(other), m_sequence(other.m_sequence), m_scale(other.m_scale)
{
}

VA(0x005d6660, 0xfd)
t_combat_actor_model::t_combat_actor_model(t_cached_ptr<t_combat_actor_model_definition> definition, double scale)
	: t_actor_model<t_combat_actor_model_definition>(definition), m_scale(scale)
{
}

VA(0x005d6760, 0x106)
t_combat_actor_model::~t_combat_actor_model()
{
}

VA(0x005d6870, 0x7f)
t_abstract_cache<t_actor_sequence> t_combat_actor_model::get_cache(std::string const&    name,
                                                                   t_screen_point const& offset) const
{
	if (m_scale == 1.0)
		return get_actor_sequence_cache(name, offset);
	else
		return get_scaled_actor_sequence_cache(name, offset, m_scale);
}

VA(0x005d68f0, 0x133)
t_cached_ptr<t_actor_sequence> t_combat_actor_model::get_sequence_ptr(t_combat_actor_action_id action,
                                                                      t_direction              direction) const
{
	assert(action >= 0 && action < k_combat_actor_action_count);
	assert(direction >= 0 && direction < k_direction_count);
	m_sequence = get_sequence_cache(action, direction).get();
	return m_sequence;
}

template class t_actor_model<t_combat_actor_model_definition>;
