// Gives one hero twice the usual spell points.
//
// Evidence: the debug map has the class.
#ifndef ADV_MANA_VORTEX_H
#define ADV_MANA_VORTEX_H

#include <string>

#include "stationary_adventure_object.h"

class t_adv_mana_vortex : public t_stationary_adventure_object
{
public:
	t_adv_mana_vortex(std::string const& model_name);

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                              t_adventure_frame* frame);

protected:
	virtual int  get_version() const;
	virtual void process_new_day();
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool write(std::streambuf& stream) const;

	int m_days_left; // until it is full again
}; // SIZE(t_adv_mana_vortex, 0x5c)

#endif
