// The places of the adventure map that every hero can use once.
//
// Evidence: t_hero::has_visited() fixes the member; the debug map has the names. This header has only what the units matched so
// far use.
#ifndef SINGLE_USE_OBJECT_H
#define SINGLE_USE_OBJECT_H

#include "owned_adv_object.h"

class t_single_use_object : public t_stationary_adventure_object
{
public:
	int get_single_use_id() const // the number of the place among those of its kind
	{
		return m_single_use_id;
	}

protected:
	int m_single_use_id;
};

#endif
