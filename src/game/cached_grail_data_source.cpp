#include "precompiled.h"

#include "cached_grail_data_source.h"

bool t_cached_grail_data_source::gets_global_grail_effects(t_town_type town_type) const
{
	if (!m_is_cached[town_type])
	{
		m_values[town_type] = m_source.gets_global_grail_effects(town_type);
		m_is_cached.set(town_type);
	}
	return m_values[town_type];
}
