// An obelisk, which the game calls Oracle, shows a piece of the map where the treasure of its color
// is.
//
// Evidence: the debug map has the class.
#ifndef ADV_OBELISK_H
#define ADV_OBELISK_H

#include <string>

#include "bool_array.h"
#include "stationary_adventure_object.h"

class t_adv_obelisk : public t_stationary_adventure_object
{
public:
	t_adv_obelisk(std::string const& model_name);

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                               t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual int   get_version() const;
	virtual void  initialize(t_adventure_map& map);
	virtual void  place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool  read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool  write(std::streambuf& stream) const;

protected:
	// Chooses the place of the treasure: near one of the markers, or near this
	// obelisk if the color has none.
	void place_artifact(t_adventure_map* map, t_army* army);

	t_bool_array m_visited; // by each player
}; // SIZE(t_adv_obelisk, 0x68)

#endif
