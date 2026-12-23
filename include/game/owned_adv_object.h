// The objects that do not move, and those of them that a player can own.
//
// Evidence: as for adventure_object.h.
#ifndef OWNED_ADV_OBJECT_H
#define OWNED_ADV_OBJECT_H

#include "adventure_object.h"

class t_abstract_stationary_adv_object : virtual public t_abstract_adv_object
{
};

class t_stationary_adventure_object : public t_abstract_stationary_adv_object, public t_adventure_object
{
};

class t_owned_adv_object : public t_stationary_adventure_object
{
public:
	virtual void set_owner(int player_number);
};

#endif
