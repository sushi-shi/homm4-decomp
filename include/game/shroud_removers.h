// Objects that show a part of the map to those who visit them.
//
// Evidence: the vftable 0x00993A20 has the functions of the base class. Its members are not described yet.
#ifndef SHROUD_REMOVERS_H
#define SHROUD_REMOVERS_H

#include "stationary_adventure_object.h"

class t_shroud_remover : public t_stationary_adventure_object
{
public:
	t_shroud_remover(t_stationary_adventure_object const& other);

	virtual void do_logic(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame);
	virtual void show_dialog(bool unknown, t_adv_map_point const& point);
	virtual bool get_visited(unsigned int team);
	virtual void set_visited(unsigned int team);
};

#endif
