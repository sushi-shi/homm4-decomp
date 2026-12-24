// A mine, which gives its owner some material each day.
//
// Evidence: only what the players use is described.
#ifndef MINE_H
#define MINE_H

#include "ownable_garrisonable_adv_object.h"

class t_mine : public t_ownable_garrisonable_adv_object
{
public:
	int get_production() const;
};

#endif
