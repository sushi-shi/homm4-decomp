// The window that shows the adventure map.
//
// Evidence: the constructor and the destructor fix the members of both classes, the debug map has
// the names of the functions. What the header of t_map_renderer includes stands here: the
// initializers of script_creature_action, which sees this window but not the adventure map, are
// those of the size of a tile and of abstract_tile.h. The members of t_abstract_bitmap stand in
// front of those of t_shared_ptr<t_dib_section>, so t_dib_section is known here.
#ifndef ADVENTURE_MAP_WINDOW_H
#define ADVENTURE_MAP_WINDOW_H

#include "abstract_tile.h"
#include "adv_map_point.h"
#include "bitmap_cursor.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "dib_section.h"
#include "handler.h"
#include "map_renderer.h"
#include "shared_ptr.h"
#include "tile_size.h"
#include "window.h"

class t_adventure_frame;
class t_adventure_map;
class t_adventure_object;
class t_adventure_spell_targeter;
class t_animation;
class t_army;
class t_army_mover;
struct t_adventure_path_point;

// What the window of the game and the one of a teleporter have in common.
class t_adventure_map_window_base : public t_window, public t_map_renderer
{
public:
	t_adventure_map_window_base(t_screen_rect const& rect, t_adventure_frame* frame, t_window* parent);

	void               center_view(t_screen_point point);
	void               center_view(t_level_map_point_2d const& point);
	t_adventure_frame* get_frame() const
	{
		return m_frame;
	}
	t_adventure_map&       get_map();
	t_adventure_map const& get_map() const;
	void                   move_view(t_screen_point point);

	virtual void paint(t_paint_surface& surface);

protected:
	virtual t_shared_ptr<t_abstract_bitmap<unsigned short> > create_back_buffer(t_screen_point const& size);
	virtual void                                             on_rects_dirtied(std::vector<t_screen_rect> const& rects);
	virtual void on_view_moved(int level, t_screen_point const& pos, t_screen_point const& size);

	t_shared_ptr<t_dib_section<unsigned short> > m_back_buffer;
	t_adventure_frame*                           m_frame;
	t_counted_ptr<t_adventure_map>               m_adventure_map;
}; // SIZE(t_adventure_map_window_base, 0xe4)

class t_adventure_map_window : public t_adventure_map_window_base
{
public:
	t_adventure_map_window(t_screen_rect const& rect, t_adventure_frame* frame);
	virtual ~t_adventure_map_window();

	int                    adv_object_hit_test(t_screen_point const& point) const; // -1 for none
	void                   check_enemy_attack(t_army* army, t_handler handler);
	void                   clear_enemy_attack();
	void                   clear_spell_targeter();
	bool                   enemy_is_moving() const
	{
		return m_enemy_army != 0;
	}
	t_bitmap_cursor const& get_activate_cursor() const
	{
		if (use_boat_cursors())
			return m_boat_activate_cursor;
		return m_activate_cursor;
	}
	t_bitmap_cursor const& get_attack_cursor() const
	{
		return m_attack_cursor;
	}
	virtual std::string    get_help_text(t_screen_point point) const;
	t_bitmap_cursor const& get_move_cursor() const
	{
		if (use_boat_cursors())
			return m_boat_move_cursor;
		return m_move_cursor;
	}
	t_bitmap_cursor const& get_normal_cursor() const
	{
		return m_normal_cursor;
	}
	t_army*                     get_attacking_army() const;
	t_adventure_object*         get_object(t_screen_point point) const;
	t_counted_ptr<t_army_mover> get_object_mover()
	{
		return m_object_mover;
	}
	t_bitmap_cursor const& get_transfer_cursor() const
	{
		return m_transfer_cursor;
	}
	bool                   halt_movement();
	bool                   is_visible(t_screen_point const& point) const;
	bool                   is_visible(t_level_map_point_2d const& point) const;
	virtual void           left_button_down(t_mouse_event const& event);
	virtual void           left_button_up(t_mouse_event const& event);
	virtual void           left_double_click(t_mouse_event const& event);
	virtual void           mouse_move(t_mouse_event const& event);
	void                   move_enemy_army(t_army* army, t_adv_map_point const& point);
	virtual void           on_close();
	virtual void           on_size_change(t_screen_rect const& rect);
	virtual void           paint(t_paint_surface& surface);
	virtual void           right_button_up(t_mouse_event const& event);
	void                   run_object_mover(t_counted_ptr<t_army_mover> mover, bool can_cancel);
	void                   set_frame(t_adventure_frame* frame)
	{
		m_frame = frame;
	}
	void                   set_spell_targeter(t_counted_ptr<t_adventure_spell_targeter> targeter);
	void                   update_cursor();
	bool                   use_boat_cursors() const;

protected:
	virtual t_shared_ptr<t_abstract_bitmap<unsigned short> > create_back_buffer(t_screen_point const& size);
	void                                                     drag(t_screen_point point);
	bool                   get_bridge_point(t_screen_point const& point, t_adv_map_point& result) const;
	t_bitmap_cursor const& get_move_cursor(t_adventure_path_point const& point) const;
	t_mouse_window*        get_new_cursor(t_screen_point point) const;
	bool                   get_path_point(t_adv_map_point const& point, t_adventure_path_point& result) const;
	bool                   get_path_point(t_screen_point const& point, t_adventure_path_point& result) const;
	bool                   hidden_by_fog_of_war(t_adventure_object const& object) const;
	virtual void           on_rects_dirtied(std::vector<t_screen_rect> const& rects);
	virtual void           on_view_moved(int level, t_screen_point const& pos, t_screen_point const& size);
	void                   update_cursor(t_screen_point point);

	t_bitmap_cursor                              m_activate_cursor;
	t_bitmap_cursor                              m_boat_activate_cursor;
	t_bitmap_cursor                              m_anchor_cursor; // for a ship at the coast
	t_bitmap_cursor                              m_attack_cursor;
	t_counted_ptr<t_army>                        m_enemy_army; // that moves or attacks now
	t_shared_ptr<t_dib_section<unsigned short> > m_back_buffer; // hides that of the base, which stays empty here
	bool                                         m_is_dragging; // the mouse pulls the map
	t_screen_point                               m_drag_point;  // on the screen
	t_counted_ptr<t_army_mover>                  m_object_mover;
	t_bitmap_cursor                              m_normal_cursor;
	t_bitmap_cursor                              m_move_cursor;
	t_bitmap_cursor                              m_boat_move_cursor;
	t_counted_ptr<t_mouse_window>                m_spell_cursor;
	t_cached_ptr<t_animation>                    m_spell_animation;
	t_counted_ptr<t_adventure_spell_targeter>    m_spell_targeter; // while the player chooses the target of a spell
	t_bitmap_cursor                              m_transfer_cursor;
}; // SIZE(t_adventure_map_window, 0x154)

#endif
