// What all objects of the adventure map that move share: the color of the flag and the highlight.
//
// Evidence: the constructor (0x00402d40) fixes the member. The campaign editor has
// abstract_adv_actor.cpp and neither actor.cpp nor adventure_object.cpp, and in the debug map
// t_copy_on_write_ptr<t_impl> is completed in front of the classes of cached_ptr.h.
#ifndef ABSTRACT_ADV_ACTOR_H
#define ABSTRACT_ADV_ACTOR_H

#include "abstract_adv_object.h"
#include "copy_on_write_ptr.h"

class t_adv_actor_model;

namespace abstract_adv_actor_details
{
	class t_impl; // the color of the flag, the flag and the highlight
}

class t_abstract_adv_actor : virtual public t_abstract_adv_object
{
public:
	t_abstract_adv_actor();
	t_abstract_adv_actor(t_abstract_adv_actor const& other);
	virtual ~t_abstract_adv_actor();

	t_abstract_adv_actor& operator=(t_abstract_adv_actor const& other);

	virtual void accept(t_abstract_adv_object_visitor& visitor);
	virtual void accept(t_abstract_adv_object_visitor& visitor) const;
	virtual bool animates() const;
	virtual void draw_subimage_to(int subimage, unsigned long time, t_screen_rect const& clip,
	                              t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point, int opacity) const;
	virtual void draw_subimage_to(int subimage, unsigned long time, t_abstract_bitmap<unsigned short>& destination,
	                              t_screen_point const& point) const;
	virtual void draw_to(unsigned long time, t_screen_rect const& clip, t_abstract_bitmap<unsigned short>& destination,
	                     t_screen_point const& point) const;
	virtual void draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point) const;
	virtual t_footprint const&       get_footprint() const;
	virtual t_screen_point           get_frame_offset() const;
	virtual t_adv_actor_model const& get_model() const = 0;
	virtual t_screen_rect            get_rect() const;
	virtual t_screen_rect            get_rect(unsigned long time) const;
	virtual int                      get_subimage_count() const;
	virtual int                      get_subimage_depth_offset(int subimage) const;
	virtual t_screen_rect            get_subimage_rect(int subimage) const;
	virtual t_screen_rect            get_subimage_rect(int subimage, unsigned long time) const;
	virtual bool                     hit_test(unsigned long time, t_screen_point const& point) const;
	virtual bool                     needs_redrawing(unsigned long old_time, unsigned long new_time) const;
	virtual bool                     subimage_animates(int subimage) const;
	virtual bool                     subimage_is_underlay(int subimage) const;
	virtual bool                     subimage_needs_redrawing(int subimage, unsigned long old_time, unsigned long new_time) const;
	virtual bool                     visible_through_obstacles(int subimage) const;

	void enable_highlight(bool enable);
	bool is_highlighted() const;

protected:
	virtual void on_model_changed();
	void         set_flag_color(t_player_color color);

private:
	virtual bool do_animates() const = 0;
	virtual void do_draw_to(unsigned long time, t_screen_rect const& clip, t_abstract_bitmap<unsigned short>& destination,
	                        t_screen_point const& point, int opacity) const = 0;
	virtual void do_draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination,
	                        t_screen_point const& point) const = 0;
	virtual t_screen_rect do_get_rect() const = 0;
	virtual t_screen_rect do_get_rect(unsigned long time) const = 0;
	virtual bool          do_hit_test(unsigned long time, t_screen_point const& point) const = 0;
	virtual bool          do_needs_redrawing(unsigned long old_time, unsigned long new_time) const = 0;
	virtual bool          do_visible_through_obstacles() const;

	t_copy_on_write_ptr<abstract_adv_actor_details::t_impl> m_impl;
};

#endif
