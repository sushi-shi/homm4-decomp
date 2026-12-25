// A window with creatures or a hero on the terrain of a town, as they look in combat. They walk,
// wait, and show their other actions from time to time.
//
// Evidence: the debug map has both classes and the names of their functions, without the display's
// invalidate, which every caller expands here. The names of the members are ours.
#ifndef COMBAT_MODEL_WINDOW_H
#define COMBAT_MODEL_WINDOW_H

#include "bitmap_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "creature_type.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "town_type.h"
#include "window.h"

#include <vector>

class t_combat_actor_display;
class t_combat_actor_model;
class t_hero;

class t_combat_model_window : public t_window
{
public:
	t_combat_model_window(t_screen_rect const& rect, t_window* parent); // empty
	t_combat_model_window(t_screen_rect const& rect, t_window* parent, t_creature_type type);
	t_combat_model_window(t_screen_rect const& rect, t_window* parent, t_hero const& hero);

	virtual void paint(t_paint_surface& surface);
	void         set(t_creature_type type);
	void         set(t_hero const& hero);
	void         set(t_town_type town_type); // the terrain

protected:
	void initialize();
	void set(t_cached_ptr<t_combat_actor_model> model, int count);

	std::vector<t_counted_ptr<t_combat_actor_display> > m_actors;
	t_cached_ptr<t_bitmap_group>                        m_backdrop;
	t_screen_point                                      m_backdrop_origin;
	t_cached_ptr<t_bitmap_group>                        m_layout; // where the creatures stand, for each number of them
	double                                              m_scale;
}; // SIZE(t_combat_model_window, 0xf8)

#endif
