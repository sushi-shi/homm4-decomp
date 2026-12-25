#include "precompiled.h"

#include "null_grail_data_source.h"

t_null_grail_data_source& t_null_grail_data_source::get()
{
	static t_null_grail_data_source s_null_grail_data_source;

	return s_null_grail_data_source;
}

bool t_null_grail_data_source::gets_global_grail_effects(t_town_type town_type) const
{
	return false;
}
