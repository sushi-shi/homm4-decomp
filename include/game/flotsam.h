// Flotsam holds some gold and some wood for the first army that comes.
//
// Evidence: the constructor and read have all members.
#ifndef FLOTSAM_H
#define FLOTSAM_H

#include "owned_adv_object.h"

class t_flotsam : public t_stationary_adventure_object
{
public:
	t_flotsam(t_stationary_adventure_object const& object);

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                               t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual bool  read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool  write(std::streambuf& stream) const;

private:
	int m_gold;
	int m_wood;
}; // SIZE(t_flotsam, 0x60)

#endif
