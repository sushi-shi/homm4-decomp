// Shows the battlefield: the ground, which is drawn once, and what stands on it,
// from the back to the front.
//
// The window is divided into squares. Each square knows the objects that show in it, so that
// painting a part of the window looks only at those.
//
// Evidence: the debug map has the names of the classes and their functions, those of the members
// are ours. m_area_shader is new in Complete, and so is show_combat_grid, whose name is ours too.
#ifndef BATTLEFIELD_WINDOW_H
#define BATTLEFIELD_WINDOW_H

#include <string>
#include <vector>

#include "battlefield.h"
#include "battlefield_preset_map_in_game.h"
#include "cached_ptr.h"
#include "combat_area_shader.h"
#include "combat_object_list.h"
#include "counted_ptr.h"
#include "owned_ptr.h"
#include "paint_surface.h"
#include "screen_point.h"
#include "window.h"

class t_battlefield_terrain_map;

// The objects of each square of a window.
class t_battle_view_cells : public std::vector<t_combat_object_list>
{
public:
	t_combat_object_list& get(t_screen_point const& point)
	{
		return *(begin() + point.y * m_size.x + point.x);
	}
	t_combat_object_list const& get(t_screen_point const& point) const
	{
		return *(begin() + point.y * m_size.x + point.x);
	}
	t_screen_point const& get_size() const
	{
		return m_size;
	}
	void set_size(t_screen_point const& size);

private:
	t_screen_point m_size;
};

class t_battlefield_window : public t_window
{
public:
	t_battlefield_window(t_screen_point const& position, t_window* parent, t_counted_ptr<t_battlefield> battlefield,
	                     t_battlefield_terrain_map const&                                     terrain_map,
	                     std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps, bool draw_ground);
	virtual ~t_battlefield_window();

	virtual std::string   get_help_text(t_screen_point point) const;
	t_combat_object_list& get_objects(t_screen_point const& point);
	void                  invalidate_object(t_abstract_combat_object& object);
	virtual void          left_button_down(t_mouse_event const& event);
	virtual void          left_button_up(t_mouse_event const& event);
	virtual void          mouse_move(t_mouse_event const& event);
	virtual void          paint(t_paint_surface& surface);
	// Draws what lies flat on the ground into the picture of the ground, and takes it
	// away from the battlefield.
	void         remove_underlays();
	virtual void right_button_up(t_mouse_event const& event);
	void         show_combat_grid(bool show);
	void         update_cursor();

protected:
	void draw_preset_background_onto(std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps,
	                                 t_abstract_bitmap<unsigned short>*                                  bitmap);
	void update_cursor(t_screen_point point);

private:
	t_counted_ptr<t_battlefield>                    m_battlefield;
	t_counted_ptr<t_combat_area_shader>             m_area_shader;
	unsigned long                                   m_time; // when it was made; no object asks for it
	t_owned_ptr<t_abstract_bitmap<unsigned short> > m_background;
	t_battle_view_cells                             m_shadow_cells;
	t_battle_view_cells                             m_cells;
}; // SIZE(t_battlefield_window, 0x104)

#endif
