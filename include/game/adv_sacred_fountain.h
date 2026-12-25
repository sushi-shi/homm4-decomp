// A sacred fountain raises the spell points of every hero who comes for the first time.
#ifndef ADV_SACRED_FOUNTAIN_H
#define ADV_SACRED_FOUNTAIN_H

#include "single_use_object.h"

class t_adv_sacred_fountain : public t_single_use_object
{
public:
	t_adv_sacred_fountain(std::string const& model_name);

	virtual std::string add_icons(t_basic_dialog* dialog, std::string const& text, std::vector<t_hero*> const& heroes);
	virtual void        visit(t_hero* hero);
}; // SIZE(t_adv_sacred_fountain, 0x5c)

#endif
