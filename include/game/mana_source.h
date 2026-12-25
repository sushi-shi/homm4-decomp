// A mana source fills up the spell points of heroes. How much it gives depends on its kind. What
// other sources gave the hero on the same day is taken off.
//
// Evidence: the constructor has no members.
#ifndef MANA_SOURCE_H
#define MANA_SOURCE_H

#include "owned_adv_object.h"

class t_external_string;

class t_mana_source : public t_stationary_adventure_object
{
public:
	t_mana_source(std::string const& model_name);

	virtual void        activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                                     t_adventure_frame* frame);
	virtual std::string get_balloon_help() const;
	virtual void        right_click(t_mouse_event const& event, t_adventure_frame* frame);

	int get_charge_rate() const; // in percent of the most that a hero can have

protected:
	bool        benefits(t_army* army) const; // a hero of the army can get spell points
	std::string replace_text(std::string const& text) const;
}; // SIZE(t_mana_source, 0x58)

extern t_external_string const k_text_no_benefit;

#endif
