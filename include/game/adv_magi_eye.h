// Who visits a Window of the Magi (the keyword is hut_of_the_magi) sees the land around each eye of
// its color.
//
// Evidence: the debug map has the class.
#ifndef ADV_MAGI_EYE_H
#define ADV_MAGI_EYE_H

#include <string>

#include "stationary_adventure_object.h"

class t_adv_magi_eye : public t_stationary_adventure_object
{
public:
	t_adv_magi_eye(std::string const& model_name)
		: t_stationary_adventure_object(model_name)
	{
	}

	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
}; // SIZE(t_adv_magi_eye, 0x58)

#endif
