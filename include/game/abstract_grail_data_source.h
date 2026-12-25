// Tells whose grail effects a creature enjoys everywhere on the map.
#ifndef ABSTRACT_GRAIL_DATA_SOURCE_H
#define ABSTRACT_GRAIL_DATA_SOURCE_H

#include "town_type.h"

class t_abstract_grail_data_source
{
public:
	virtual ~t_abstract_grail_data_source()
	{
	}

	virtual bool gets_global_grail_effects(t_town_type town_type) const = 0;

	int get_grail_spell_bonus(t_town_type town_type) const;
}; // SIZE(t_abstract_grail_data_source, 0x4)

#endif
