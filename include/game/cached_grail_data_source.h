// Asks another source once for each town type, and remembers the answers.
#ifndef CACHED_GRAIL_DATA_SOURCE_H
#define CACHED_GRAIL_DATA_SOURCE_H

#include "abstract_grail_data_source.h"
#include "town_type_set.h"

class t_cached_grail_data_source : public t_abstract_grail_data_source
{
public:
	t_cached_grail_data_source(t_abstract_grail_data_source const& source)
		: m_source(source)
	{
		m_is_cached.reset();
	}

	virtual bool gets_global_grail_effects(t_town_type town_type) const;

private:
	mutable t_town_type_set             m_values;
	mutable t_town_type_set             m_is_cached;
	t_abstract_grail_data_source const& m_source;
}; // SIZE(t_cached_grail_data_source, 0x10)

#endif
