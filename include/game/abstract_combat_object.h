// Everything that stands on a battlefield: creatures, walls, obstacles, shadows and labels.
//
// Evidence: the virtual functions stand in the order of the tables 0x009707dc and
// 0x009707f4, with the names of the debug map; the members come from the constructor 0x0040f200 and
// from set_shadow_displacement, move, set_screen_position, fade_out and set_alpha behind it.
#ifndef ABSTRACT_COMBAT_OBJECT_H
#define ABSTRACT_COMBAT_OBJECT_H

#include <streambuf>

#include "battlefield_size.h"
#include "combat_object_list.h"
#include "combat_saveable_object.h"
#include "counted_ptr.h"
#include "handler.h"
#include "map_point_3d.h"
#include "screen_point.h"
#include "screen_rect.h"

class t_attackable_object;
class t_battlefield;
class t_combat_action_message;
class t_combat_footprint;
class t_combat_object_fader;
class t_compound_object;
struct t_map_rect_2d;

template <class t_pixel>
class t_abstract_bitmap;

int const k_underlay_depth = 20000; // what lies on the ground is drawn before all that stands

class t_combat_object_base
{
public:
	virtual ~t_combat_object_base();

	virtual bool can_be_attacked() const;
	virtual int  get_footprint_size() const = 0;
	virtual bool is_creature() const;
	virtual bool is_permanent() const;

	t_map_point_2d            get_cell_position() const
	{
		return m_position >> k_subcell_shift;
	}
	t_map_rect_2d             get_cell_rect() const;
	t_combat_footprint const& get_footprint() const;
	t_map_point_3d            get_footprint_center() const
	{
		int half_size = get_footprint_size() << 3;

		return m_position + t_map_point_2d(half_size, half_size);
	}
	t_map_point_2d            get_footprint_center(t_map_point_2d const& position) const;
	int                       get_half_footprint_size() const // in parts of a cell
	{
		return get_footprint_size() << 3;
	}
	t_map_point_3d const&     get_position() const // in parts of a cell, 16 for each
	{
		return m_position;
	}
	bool                      in_footprint(t_map_point_2d const& position) const;

protected:
	t_map_point_3d m_position;
}; // SIZE(t_combat_object_base, 0x10)

class t_abstract_combat_object : public t_combat_saveable_object, public t_combat_object_base
{
public:
	static unsigned short get_version();

	t_abstract_combat_object(t_battlefield* battlefield);

	virtual bool                 blocks_movement() const;
	virtual void                 draw_shadow_to(unsigned long time, t_screen_rect const& source, t_abstract_bitmap<unsigned short>& bitmap,
	                                            t_screen_point const& position) const = 0;
	virtual void                 draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap,
	                                            t_screen_point const& position) const = 0;
	virtual void                 draw_to(unsigned long time, t_screen_rect const& source, t_abstract_bitmap<unsigned short>& bitmap,
	                                     t_screen_point const& position) const = 0;
	virtual void                 draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap,
	                                     t_screen_point const& position) const = 0;
	virtual t_attackable_object* get_attackable_object();
	virtual t_compound_object*   get_compound_object() const;
	virtual int                  get_depth() const; // a greater depth is drawn earlier
	virtual int                  get_height() const = 0;
	virtual int                  get_normal_alpha() const;
	virtual t_screen_rect        get_rect() const = 0;
	virtual t_screen_rect        get_rect(unsigned long time) const = 0;
	virtual t_screen_rect        get_shadow_rect() const = 0;
	virtual t_screen_rect        get_shadow_rect(unsigned long time) const = 0;
	virtual bool                 hinders_movement() const;
	virtual bool                 hit_test(unsigned long time, t_screen_point const& point) const = 0;
	virtual bool                 is_animated() const = 0;
	virtual bool                 is_elevated() const;
	virtual bool                 is_quicksand() const;
	virtual bool                 is_underlay() const = 0;
	virtual bool                 obscures_vision() const;
	virtual void                 on_battlefield_destruction();
	virtual void                 on_moved(bool cell_changed);
	virtual void                 on_moving();
	virtual void                 on_placed();
	virtual void                 on_removed();
	virtual void                 on_turned();
	virtual void                 on_turning();
	virtual void                 place_during_read(t_battlefield& battlefield);
	virtual bool                 needs_redrawing(unsigned long old_time, unsigned long new_time) const = 0;
	virtual void                 set_alpha(t_battlefield& battlefield, int alpha);

	void clear_fader();
	void fade_in(t_battlefield& battlefield, int alpha, t_combat_action_message const& message);
	void fade_out(t_battlefield& battlefield, t_combat_action_message const& message);
	void fade_out(t_battlefield& battlefield, t_handler handler, t_combat_action_message const& message);
	int  get_alpha() const
	{
		return m_alpha;
	}
	t_combat_object_list::iterator get_list_position()
	{
		return m_list_position;
	}
	int  get_maximum_alpha() const
	{
		return m_maximum_alpha;
	}
	t_screen_point const& get_screen_position() const
	{
		return m_screen_position;
	}
	t_screen_point const& get_shadow_screen_point() const
	{
		return m_shadow_screen_point;
	}
	t_screen_rect const& get_shadow_view_rect() const // in the cells of t_battlefield_window
	{
		return m_shadow_view_rect;
	}
	t_screen_rect const& get_view_rect() const
	{
		return m_view_rect;
	}
	bool is_fading() const
	{
		return m_fader != NULL;
	}
	bool is_on_draw_list() const
	{
		return m_is_on_draw_list;
	}
	void move(t_battlefield& battlefield, t_map_point_3d const& position);
	void set_list_position(t_combat_object_list::iterator position)
	{
		m_list_position = position;
	}
	void set_maximum_alpha(int alpha)
	{
		m_maximum_alpha = alpha;
	}
	void set_on_draw_list(bool is_on_list)
	{
		m_is_on_draw_list = is_on_list;
	}
	void set_screen_position(t_screen_point const& position);
	void set_shadow_displacement(int displacement, t_battlefield const& battlefield);
	void set_shadow_view_rect(t_screen_rect const& rect)
	{
		m_shadow_view_rect = rect;
	}
	void set_view_rect(t_screen_rect const& rect)
	{
		m_view_rect = rect;
	}

protected:
	bool read_data(std::streambuf& stream, unsigned short version);
	bool write_data(std::streambuf& stream) const;

private:
	int                                  m_alpha; // 0 to 15
	t_counted_ptr<t_combat_object_fader> m_fader;
	t_combat_object_list::iterator       m_list_position; // among the objects of the battlefield; NULL while it is not there
	int                                  m_maximum_alpha; // 15, goes into a saved game behind the alpha
	bool                                 m_is_on_draw_list;
	t_screen_point                       m_screen_position;
	int                                  m_shadow_displacement;
	t_screen_point                       m_shadow_screen_point;
	t_screen_rect                        m_shadow_view_rect;
	t_screen_rect                        m_view_rect;
}; // SIZE(t_abstract_combat_object, 0x60)

#endif
