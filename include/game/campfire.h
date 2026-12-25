// A campfire holds some gold and some of another material for the first army that comes.
//
// Evidence: the constructor and read have all members.
#ifndef CAMPFIRE_H
#define CAMPFIRE_H

#include "material_amount.h"
#include "owned_adv_object.h"

class t_campfire : public t_stationary_adventure_object
{
public:
	t_campfire(t_stationary_adventure_object const& object);

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                               t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual bool  read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool  write(std::streambuf& stream) const;

private:
	int               m_gold;
	t_material_amount m_material;
}; // SIZE(t_campfire, 0x64)

#endif
