// The ring for a creature with the creature's portrait in it.
#ifndef CREATURE_ICON_WINDOW_H
#define CREATURE_ICON_WINDOW_H

#include "bitmap_group.h"
#include "cached_ptr.h"
#include "screen_rect.h"
#include "window.h"

class t_abstract_creature;
class t_bitmap_layer_cache_window;

class t_creature_icon_window : public t_window
{
public:
	// The creature may be NULL.
	t_creature_icon_window(t_screen_rect const& rect, t_window* parent, t_abstract_creature const* creature, bool as_living);

	void clear_creature();
	void set_creature(t_abstract_creature const* creature, bool as_living);

protected:
	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_bitmap_layer_cache_window* m_portrait;
	int                          m_size;
}; // SIZE(t_creature_icon_window, 0xd4)

#endif
