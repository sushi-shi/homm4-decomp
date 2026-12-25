// A temple gives morale until the next combat: most to the creatures of its own alignment, less to
// those of the two that are next to it.
//
// Evidence: the debug map has the class.
#ifndef ADV_TEMPLE_H
#define ADV_TEMPLE_H

#include <string>

#include "linkage_data.h"
#include "owned_adv_object.h"
#include "town_type.h"

class t_adv_temple : public t_stationary_adventure_object
{
public:
	t_adv_temple(std::string const& model_name);
	t_adv_temple(t_town_type alignment);

	t_town_type get_alignment() const
	{
		return static_cast<t_town_type>(get_major_subtype());
	}

	virtual void        activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                                     t_adventure_frame* frame);
	virtual std::string get_balloon_help() const;
	virtual void        right_click(t_mouse_event const& event, t_adventure_frame* frame);
}; // SIZE(t_adv_temple, 0x58)

// Becomes a temple when the game starts.
class t_random_temple : public t_stationary_adventure_object
{
public:
	t_random_temple(std::string const& model_name);

	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool preplacement(t_adventure_map& map, int pass);
	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);

private:
	t_town_type    m_alignment;
	t_linkage_data m_linkage_data;
}; // SIZE(t_random_temple, 0x78)

#endif
