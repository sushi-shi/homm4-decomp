// What an object must have to stand on a map: a place to be drawn, a footprint and an owner.
//
// Evidence: the debug build has an object file abstract_adv_object. The numbers of its initializers
// exclude adventure_object_memory_cache.h, which adventure_object.h needs.
#ifndef ABSTRACT_ADV_OBJECT_H
#define ABSTRACT_ADV_OBJECT_H

#include <memory>

#include "player_color.h"
#include "screen_point.h"
#include "screen_rect.h"

class t_abstract_adv_object_visitor;
class t_footprint;
template <class t_pixel>
class t_abstract_bitmap;

class t_abstract_adv_object
{
public:
	virtual ~t_abstract_adv_object();

	virtual void                                 accept(t_abstract_adv_object_visitor& visitor) = 0;
	virtual void                                 accept(t_abstract_adv_object_visitor& visitor) const = 0;
	virtual bool                                 animates() const = 0;
	virtual bool                                 can_be_hidden() const; // the fog of war hides armies and piles of artifacts
	virtual std::auto_ptr<t_abstract_adv_object> clone() const = 0;
	virtual void draw_shadow_to(unsigned long time, t_screen_rect const& clip, t_abstract_bitmap<unsigned short>& destination,
	                            t_screen_point const& point) const = 0;
	virtual void draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point) const;
	virtual void draw_subimage_to(int subimage, unsigned long time, t_screen_rect const& clip,
	                              t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point, int opacity) const = 0;
	virtual void draw_subimage_to(int subimage, unsigned long time, t_abstract_bitmap<unsigned short>& destination,
	                              t_screen_point const& point) const;
	virtual void draw_to(unsigned long time, t_screen_rect const& clip, t_abstract_bitmap<unsigned short>& destination,
	                     t_screen_point const& point) const = 0;
	virtual void draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point) const;
	virtual t_footprint const& get_footprint() const = 0;
	virtual t_player_color     get_player_color() const;
	virtual t_screen_rect      get_rect() const = 0;
	virtual t_screen_rect      get_rect(unsigned long time) const = 0;
	virtual t_screen_rect      get_shadow_rect() const = 0;
	virtual t_screen_rect      get_shadow_rect(unsigned long time) const = 0;
	virtual int                get_subimage_count() const = 0;
	virtual int                get_subimage_depth_offset(int subimage) const = 0; // what is deeper is drawn earlier
	virtual t_screen_rect      get_subimage_rect(int subimage) const = 0;
	virtual t_screen_rect      get_subimage_rect(int subimage, unsigned long time) const = 0;
	virtual bool               hit_test(unsigned long time, t_screen_point const& point) const = 0;
	virtual bool               is_decorative() const;
	virtual bool               is_visible_to(int team) const;
	virtual bool               needs_redrawing(unsigned long old_time, unsigned long new_time) const = 0;
	virtual bool               subimage_animates(int subimage) const = 0;
	virtual bool               subimage_is_underlay(int subimage) const = 0;
	virtual bool               subimage_needs_redrawing(int subimage, unsigned long old_time, unsigned long new_time) const = 0;
	virtual bool               uses_bridge_heights() const; // stands on a bridge and not below it
	virtual bool               visible_through_obstacles(int subimage) const; // shines faintly through what covers it
}; // SIZE(t_abstract_adv_object, 0x4)

#endif
