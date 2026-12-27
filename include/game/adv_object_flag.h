// The flag on an object that shows the color of its owner.
#ifndef ADV_OBJECT_FLAG_H
#define ADV_OBJECT_FLAG_H

#include "fixed_ints.h"
#include "cached_ptr.h"
#include "adv_object_image.h"
#include "player_color.h"
#include "screen_point.h"
#include "screen_rect.h"

class t_animation;

class t_adv_object_flag : public t_adv_object_subimage
{
public:
	t_adv_object_flag(t_player_color color, t_screen_point const& position, i32 depth_offset);
	virtual ~t_adv_object_flag();

	static t_screen_rect const& get_flag_extent(); // around the flags of all colors

	i32  compute_frame(u32 time) const;
	i32  get_frame_count() const;
	bool hit_test(i32 frame_num, t_screen_point const& point) const;
	void set_color(t_player_color color);

	virtual void          draw_to(i32 frame_num, t_screen_rect const& rect, t_abstract_bitmap<u16>& bitmap,
                               t_screen_point const& point, i32 opacity) const;
	virtual void          draw_to(i32 frame_num, t_abstract_bitmap<u16>& bitmap, t_screen_point const& point) const;
	virtual i32           get_depth_offset() const;
	virtual t_screen_rect get_rect() const;
	virtual t_screen_rect get_rect(i32 frame_num) const;
	virtual bool          is_underlay() const;

private:
	u32 pick_time_offset() const;

	t_cached_ptr<t_animation> m_animation;
	t_player_color            m_color;
	t_screen_point            m_base_point; // of the animation
	t_screen_point            m_position;
	i32                       m_depth_offset;
	u32                       m_time_offset; // so that not all flags move in step
};

#endif
