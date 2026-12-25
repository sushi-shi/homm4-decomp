// Objects of the adventure map that set off an event of the map when an army reaches them.
#ifndef PLACED_EVENT_TRIGGER_H
#define PLACED_EVENT_TRIGGER_H

#include <string>

#include "stationary_adventure_object.h"

class t_placed_event_base : public t_stationary_adventure_object
{
public:
	t_placed_event_base(std::string const& model_name)
		: t_stationary_adventure_object(model_name)
	{
	}

	std::string const& get_event_name() const
	{
		return m_event_name;
	}

	virtual int  get_version() const;
	virtual bool is_visible_to(int team) const;
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual bool trigger_event(t_army& army);
	virtual bool write(std::streambuf& stream) const;

private:
	std::string m_event_name;
}; // SIZE(t_placed_event_base, 0x68)

// Lies unseen on a cell.
class t_placed_event_trigger : public t_placed_event_base
{
public:
	t_placed_event_trigger(std::string const& model_name)
		: t_placed_event_base(model_name)
	{
	}

	virtual bool          blocks_army(t_creature_array const& army, t_path_search_type search_type) const;
	virtual t_screen_rect get_shadow_rect() const;
	virtual t_screen_rect get_shadow_rect(unsigned long time) const;
	virtual int           get_subimage_count() const;
	virtual bool          is_triggered_by(t_creature_array const& army) const;
}; // SIZE(t_placed_event_trigger, 0x68)

class t_adv_object_pandoras_box : public t_placed_event_base
{
public:
	t_adv_object_pandoras_box(std::string const& model_name)
		: t_placed_event_base(model_name)
	{
	}

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                              t_adventure_frame* frame);
	virtual bool blocks_army(t_creature_array const& army, t_path_search_type search_type) const;
	virtual bool is_triggered_by(t_creature_array const& army) const;
	virtual bool is_visible_to(int team) const;
}; // SIZE(t_adv_object_pandoras_box, 0x68)

#endif
