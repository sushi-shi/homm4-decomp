// Material that lies on the adventure map: the first army that comes takes it.
//
// Evidence: the constructors (0x00790fc0, 0x007912b0) and write have the member, the name is ours.
#ifndef MATERIAL_PILE_H
#define MATERIAL_PILE_H

#include <streambuf>
#include <string>

#include "material_amount.h"
#include "stationary_adventure_object.h"

class t_material_pile : public t_stationary_adventure_object
{
public:
	t_material_pile(t_material material);
	t_material_pile(t_stationary_adventure_object const& object);

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                               t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual bool  read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual void  right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual bool  write(std::streambuf& stream) const;

private:
	t_material_amount m_contents;
}; // SIZE(t_material_pile, 0x60)

// Puts a pile of any material in its place.
class t_random_material_pile : public t_stationary_adventure_object
{
public:
	t_random_material_pile(std::string const& model_name);

	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
}; // SIZE(t_random_material_pile, 0x58)

#endif
