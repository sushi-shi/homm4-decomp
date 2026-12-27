// The arrows on the map that show the way of an army.
#ifndef PATH_ARROW_H
#define PATH_ARROW_H

#include "fixed_ints.h"
#include "direction.h"
#include "stationary_adventure_object.h"

enum t_path_arrow_color : i32
{
	k_path_arrow_green,
	k_path_arrow_yellow,
	k_path_arrow_red,
	k_path_arrow_color_count
};

class t_path_arrow : public t_stationary_adventure_object
{
public:
	// The directions are the one to the cell and the one to the next cell. k_direction_count
	// stands for the end of the way.
	t_path_arrow(t_direction direction, t_direction next_direction, t_path_arrow_color color);

	virtual std::unique_ptr<t_abstract_adv_object> clone() const;
	virtual std::string                          get_name() const;
	virtual bool                                 is_event_recordable() const;
};

#endif
