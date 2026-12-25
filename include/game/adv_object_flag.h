// The flag on an object that shows the color of its owner.
//
// Evidence: the constructor has all members.
#ifndef ADV_OBJECT_FLAG_H
#define ADV_OBJECT_FLAG_H

#include "cached_ptr.h"
#include "adv_object_image.h"
#include "animation.h"
#include "player_color.h"
#include "screen_point.h"
#include "screen_rect.h"

class t_adv_object_flag : public t_adv_object_subimage
{
public:
	t_adv_object_flag(t_player_color color, t_screen_point const& position, int depth_offset);
	virtual ~t_adv_object_flag();

	static t_screen_rect const& get_flag_extent(); // around the flags of all colors

	int  compute_frame(unsigned long time) const;
	int  get_frame_count() const;
	bool hit_test(int frame_num, t_screen_point const& point) const;
	void set_color(t_player_color color);

	virtual void          draw_to(int frame_num, t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& bitmap,
	                              t_screen_point const& point, int opacity) const;
	virtual void          draw_to(int frame_num, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point) const;
	virtual int           get_depth_offset() const;
	virtual t_screen_rect get_rect() const;
	virtual t_screen_rect get_rect(int frame_num) const;
	virtual bool          is_underlay() const;

private:
	unsigned long pick_time_offset() const;

	t_cached_ptr<t_animation> m_animation;
	t_player_color            m_color;
	t_screen_point            m_base_point; // of the animation
	t_screen_point            m_position;
	int                       m_depth_offset;
	unsigned long             m_time_offset; // so that not all flags move in step
}; // SIZE(t_adv_object_flag, 0x28)

#endif
