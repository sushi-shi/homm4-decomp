// A medicine wagon has two or three potions for the army that finds it.
//
// Evidence: the debug map has the class.
#ifndef ADV_MEDICINE_WAGON_H
#define ADV_MEDICINE_WAGON_H

#include <string>
#include <vector>

#include "artifact_type.h"
#include "owned_adv_object.h"

class t_adv_medicine_wagon : public t_stationary_adventure_object
{
public:
	t_adv_medicine_wagon(std::string const& model_name);

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                               t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual void  initialize(t_adventure_map& map);
	virtual bool  read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool  write(std::streambuf& stream) const;

private:
	std::vector<t_artifact_type> m_potions;
}; // SIZE(t_adv_medicine_wagon, 0x68)

#endif
