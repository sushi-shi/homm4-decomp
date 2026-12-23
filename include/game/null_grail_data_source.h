// The source for creatures without an owner: no grail helps them.
//
// Evidence: the debug map has gets_global_grail_effects as an ordinary function. In Complete it is inline: the
// vftable's copy was folded into another unit, 0x0040c030, which happens only to inline functions.
#ifndef NULL_GRAIL_DATA_SOURCE_H
#define NULL_GRAIL_DATA_SOURCE_H

#include "abstract_grail_data_source.h"

class t_null_grail_data_source : public t_abstract_grail_data_source
{
public:
	static t_null_grail_data_source& get();

	virtual bool gets_global_grail_effects(t_town_type town_type) const
	{
		return false;
	}
};

#endif
