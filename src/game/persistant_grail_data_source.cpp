#include "precompiled.h"

#include "persistant_grail_data_source.h"

#include "enum_operators.h"
#include "streambuf_operators.h"

static u16 const k_version = 0;

t_persistant_grail_data_source::t_persistant_grail_data_source(t_abstract_grail_data_source const& source)
{
	for (t_town_type type = k_town_life; type < k_town_type_count; enum_incr(type))
		m_values.set(type, source.gets_global_grail_effects(type));
}

bool t_persistant_grail_data_source::gets_global_grail_effects(t_town_type town_type) const
{
	return m_values.test(town_type);
}

bool t_persistant_grail_data_source::read(std::streambuf& stream)
{
	u16 version = get<u16>(stream);

	if (version > k_version)
		return false;
	return m_values.read(stream);
}

bool t_persistant_grail_data_source::write(std::streambuf& stream) const
{
	put(stream, k_version);
	return m_values.write(stream);
}
