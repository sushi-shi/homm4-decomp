// Only the armies of a player who was at the keymaster's tent of its color come through.
//
// Evidence: the debug map has the class.
#ifndef ADV_BORDER_GATE_H
#define ADV_BORDER_GATE_H

#include <streambuf>
#include <string>

#include "stationary_adventure_object.h"

class t_adv_border_gate : public t_stationary_adventure_object
{
public:
	t_adv_border_gate(std::string const& model_name);

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                              t_adventure_frame* frame);
	virtual bool blocks_army(t_creature_array const& army, t_path_search_type search_type) const;
	virtual bool is_triggered_by(t_creature_array const& army) const;
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool write(std::streambuf& stream) const;
}; // SIZE(t_adv_border_gate, 0x58)

#endif
