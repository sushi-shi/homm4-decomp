// The answers of another source, once and for all, to be sent to another player of a network game.
#ifndef PERSISTANT_GRAIL_DATA_SOURCE_H
#define PERSISTANT_GRAIL_DATA_SOURCE_H

#include <streambuf>

#include "abstract_grail_data_source.h"
#include "town_type_set.h"

class t_persistant_grail_data_source : public t_abstract_grail_data_source
{
public:
	t_persistant_grail_data_source() // to be read
	{
	}
	t_persistant_grail_data_source(t_abstract_grail_data_source const& source);

	virtual bool gets_global_grail_effects(t_town_type town_type) const;

	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;

private:
	t_town_type_set m_values;
}; // SIZE(t_persistant_grail_data_source, 0x8)

#endif
