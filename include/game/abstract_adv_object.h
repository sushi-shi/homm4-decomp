// What an object must have to stand on a map: a place to be drawn, a footprint and an owner.
#ifndef ABSTRACT_ADV_OBJECT_H
#define ABSTRACT_ADV_OBJECT_H

#include <memory>

#include "fixed_ints.h"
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
	virtual std::unique_ptr<t_abstract_adv_object> clone() const = 0;
	virtual void draw_shadow_to(u32 time, t_screen_rect const& clip, t_abstract_bitmap<u16>& destination,
                             t_screen_point const& point) const = 0;
	virtual void draw_shadow_to(u32 time, t_abstract_bitmap<u16>& destination, t_screen_point const& point) const;
	virtual void draw_subimage_to(i32 subimage, u32 time, t_screen_rect const& clip,
                               t_abstract_bitmap<u16>& destination, t_screen_point const& point, i32 opacity) const = 0;
	virtual void draw_subimage_to(i32 subimage, u32 time, t_abstract_bitmap<u16>& destination,
                               t_screen_point const& point) const;
	virtual void draw_to(u32 time, t_screen_rect const& clip, t_abstract_bitmap<u16>& destination,
                      t_screen_point const& point) const = 0;
	virtual void draw_to(u32 time, t_abstract_bitmap<u16>& destination, t_screen_point const& point) const;
	virtual t_footprint const& get_footprint() const = 0;
	virtual t_player_color     get_player_color() const;
	virtual t_screen_rect      get_rect() const = 0;
	virtual t_screen_rect      get_rect(u32 time) const = 0;
	virtual t_screen_rect      get_shadow_rect() const = 0;
	virtual t_screen_rect      get_shadow_rect(u32 time) const = 0;
	virtual i32                get_subimage_count() const = 0;
	virtual i32                get_subimage_depth_offset(i32 subimage) const = 0; // what is deeper is drawn earlier
	virtual t_screen_rect      get_subimage_rect(i32 subimage) const = 0;
	virtual t_screen_rect      get_subimage_rect(i32 subimage, u32 time) const = 0;
	virtual bool               hit_test(u32 time, t_screen_point const& point) const = 0;
	virtual bool               is_decorative() const;
	virtual bool               is_visible_to(i32 team) const;
	virtual bool               needs_redrawing(u32 old_time, u32 new_time) const = 0;
	virtual bool               subimage_animates(i32 subimage) const = 0;
	virtual bool               subimage_is_underlay(i32 subimage) const = 0;
	virtual bool               subimage_needs_redrawing(i32 subimage, u32 old_time, u32 new_time) const = 0;
	virtual bool               uses_bridge_heights() const; // stands on a bridge and not below it
	virtual bool               visible_through_obstacles(i32 subimage) const; // shines faintly through what covers it
};

#endif
