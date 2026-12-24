#include "precompiled.h"

#include "persistant_grail_data_source.h"

#include "streambuf_operators.h"
#include "va.h"

DATA(0x0098e480)
static unsigned short const k_version = 0;

VA(0x007dc070, 0x15c)
t_persistant_grail_data_source::t_persistant_grail_data_source(t_abstract_grail_data_source const& source)
{
	for (int i = 0; i < k_town_type_count; i++)
		m_values[i] = source.gets_global_grail_effects((t_town_type)i);
}

VA(0x007dc1d0, 0x34)
bool t_persistant_grail_data_source::gets_global_grail_effects(t_town_type town_type) const
{
	return m_values.test(town_type);
}

VA(0x007dc210, 0x59)
bool t_persistant_grail_data_source::read(std::streambuf& stream)
{
	unsigned short version = get<unsigned short>(stream);

	if (version > k_version)
		return false;
	return m_values.read(stream);
}

VA(0x007dc270, 0x47)
bool t_persistant_grail_data_source::write(std::streambuf& stream) const
{
	put(stream, k_version);
	return m_values.write(stream);
}
