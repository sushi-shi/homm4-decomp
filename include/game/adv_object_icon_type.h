// The small pictures that stand for the objects on the map of the kingdom and of the spells of sight.
//
// Evidence: only the values that the units matched so far use are described.
#ifndef ADV_OBJECT_ICON_TYPE_H
#define ADV_OBJECT_ICON_TYPE_H

enum t_adv_object_icon_type
{
	k_adv_object_icon_none = -1,
	k_adv_object_icon_army = 1
};

class t_qualified_adv_object_type;

t_adv_object_icon_type get_icon_type(t_qualified_adv_object_type const& type);

#endif
