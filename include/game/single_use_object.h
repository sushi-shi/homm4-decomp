// The places of the adventure map that every hero can use once.
//
// Evidence: write and t_hero::has_visited() have the member; the debug map has the names.
#ifndef SINGLE_USE_OBJECT_H
#define SINGLE_USE_OBJECT_H

#include <string>
#include <vector>

#include "hero.h"
#include "owned_adv_object.h"

class t_basic_dialog;
class t_external_string;

extern t_external_string const k_text_dead_heroes_ineligible;
extern t_external_string const k_text_visited;

// t_adventure_map::get_new_single_use_id numbers the places that a hero can use once, from 0 on.
// The name is ours.
int const k_no_single_use_id = -1;

class t_single_use_object : public t_stationary_adventure_object
{
public:
	virtual void        activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                                     t_adventure_frame* frame);
	virtual std::string get_balloon_help() const;
	virtual void        initialize(t_adventure_map& map);
	virtual void        place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool        read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual void        right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual bool        write(std::streambuf& stream) const;

	int get_single_use_id() const // the number of the place among those of its kind
	{
		return m_single_use_id;
	}

protected:
	t_single_use_object(std::string const& model_name)
		: t_stationary_adventure_object(model_name)
	{
		m_single_use_id = k_no_single_use_id;
	}

	// Shows what the heroes got in the dialog. The result is the text of the dialog.
	virtual std::string add_icons(t_basic_dialog* dialog, std::string const& text, std::vector<t_hero*> const& heroes);
	virtual bool        are_all_heroes_ineligible(t_army* army) const;
	virtual void        visit(t_hero* hero) = 0;

	void set_use_id(t_adventure_map& map);
	bool visited() const; // by all heroes of the selected army

	int m_single_use_id;
}; // SIZE(t_single_use_object, 0x5c)

#endif
