// The objects that do not move, and those of them that a player can own.
//
// Evidence: as for adventure_object.h; the unit owned_adv_object has all the members of its class.
#ifndef OWNED_ADV_OBJECT_H
#define OWNED_ADV_OBJECT_H

#include "adventure_object.h"
#include "player_color.h"

class t_adv_object_model;
class t_qualified_adv_object_type;

class t_abstract_stationary_adv_object : virtual public t_abstract_adv_object
{
public:
	t_abstract_stationary_adv_object(std::string const& model_name);
	t_abstract_stationary_adv_object(t_abstract_stationary_adv_object const& other);
	virtual ~t_abstract_stationary_adv_object();

	t_adv_object_model const& get_model() const;
	std::string               get_model_name() const;
	void                      set_model(std::string const& name);

	virtual void               accept(t_abstract_adv_object_visitor& visitor);
	virtual void               accept(t_abstract_adv_object_visitor& visitor) const;
	virtual bool               animates() const;
	virtual void draw_shadow_to(unsigned long time, t_screen_rect const& clip, t_abstract_bitmap<unsigned short>& destination,
	                            t_screen_point const& point) const;
	virtual void draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point) const;
	virtual void draw_subimage_to(int subimage, unsigned long time, t_screen_rect const& clip,
	                              t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point, int unknown) const;
	virtual void draw_subimage_to(int subimage, unsigned long time, t_abstract_bitmap<unsigned short>& destination,
	                              t_screen_point const& point) const;
	virtual void draw_to(unsigned long time, t_screen_rect const& clip, t_abstract_bitmap<unsigned short>& destination,
	                     t_screen_point const& point) const;
	virtual void draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point) const;
	virtual t_footprint const& get_footprint() const;
	virtual t_screen_rect      get_rect() const;
	virtual t_screen_rect      get_rect(unsigned long time) const;
	virtual t_screen_rect      get_shadow_rect() const;
	virtual t_screen_rect      get_shadow_rect(unsigned long time) const;
	virtual int                get_subimage_count() const;
	virtual int                get_subimage_depth_offset(int subimage) const;
	virtual t_screen_rect      get_subimage_rect(int subimage) const;
	virtual t_screen_rect      get_subimage_rect(int subimage, unsigned long time) const;
	virtual bool               hit_test(unsigned long time, t_screen_point const& point) const;
	virtual bool               is_decorative() const;
	virtual bool               needs_redrawing(unsigned long old_time, unsigned long new_time) const;
	virtual bool               subimage_animates(int subimage) const;
	virtual bool               subimage_is_underlay(int subimage) const;
	virtual bool               subimage_needs_redrawing(int subimage, unsigned long old_time, unsigned long new_time) const;

protected:
	void set_flag_color(t_player_color color);

private:
	char m_unknown_4[4];
};

class t_stationary_adventure_object : public t_abstract_stationary_adv_object, public t_adventure_object
{
public:
	t_stationary_adventure_object(std::string const& model_name)
		: t_abstract_stationary_adv_object(model_name)
	{
	}

	t_screen_point                     get_dialog_bottom(t_level_map_point_2d const& point) const; // for a visitor at the point
	int                                get_major_subtype() const;
	int                                get_minor_subtype() const;
	std::string                        get_text(std::string const& key) const; // from the table of the kind of object
	t_qualified_adv_object_type const& get_type() const;

	virtual t_adv_object_icon_type get_icon_type() const;
	virtual std::string            get_name() const;
	virtual int                    get_subimage_depth_offset(int subimage) const;
	virtual bool                   is_bridge() const;
	virtual bool                   is_deleted_by_deletion_marker() const;
	virtual bool                   is_ramp() const;
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual void right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual bool write(std::streambuf& stream) const;
	virtual bool write_object(std::streambuf& stream) const;
};

class t_owned_adv_object : public t_stationary_adventure_object
{
public:
	t_owned_adv_object(std::string const& model_name)
		: t_stationary_adventure_object(model_name)
	{
		m_owner_number = -1;
		m_initial_color = k_player_gray;
		m_scouting_range = 0;
	}

	virtual void           destroy();
	virtual int            get_owner_number() const
	{
		return m_owner_number;
	}
	virtual t_player_color get_player_color() const;
	virtual int            get_scouting_range() const;
	virtual void           initialize(t_adventure_map& map);
	virtual void           place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool           read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual void           set_owner(int player_number); // less than 0 for nobody
	virtual void           update_state();
	virtual bool           write(std::streambuf& stream) const;

protected:
	virtual int compute_scouting_range() const;
	void        set_initial_color(t_player_color color)
	{
		m_initial_color = color;
	}
	void setup_flag_color();

	int            m_owner_number;
	t_player_color m_initial_color; // the owner that the map gives, until the map is ready to number the players
	int            m_scouting_range;
};

#endif
