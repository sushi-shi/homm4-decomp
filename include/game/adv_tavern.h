// A hero can be hired there.
//
// Evidence: the debug map has the class.
#ifndef ADV_TAVERN_H
#define ADV_TAVERN_H

#include <streambuf>
#include <string>

#include "stationary_adventure_object.h"

class t_adv_tavern : public t_stationary_adventure_object
{
public:
	t_adv_tavern(std::string const& model_name);

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                              t_adventure_frame* frame);
	virtual void process_new_day();
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool write(std::streambuf& stream) const;

private:
	bool m_is_empty;  // a player has hired the hero, and the next one has not come yet
	int  m_day_count; // since the last hero came
}; // SIZE(t_adv_tavern, 0x60)

#endif
