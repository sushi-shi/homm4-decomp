// The source for creatures without an owner: no grail helps them.
#ifndef NULL_GRAIL_DATA_SOURCE_H
#define NULL_GRAIL_DATA_SOURCE_H

#include "abstract_grail_data_source.h"

class t_null_grail_data_source : public t_abstract_grail_data_source
{
public:
	t_null_grail_data_source()
	{
	}

	static t_null_grail_data_source& get();

	virtual bool gets_global_grail_effects(t_town_type town_type) const;
};

#endif
