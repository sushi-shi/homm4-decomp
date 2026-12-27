// The image for morale.
#ifndef MORALE_ICON_WINDOW_H
#define MORALE_ICON_WINDOW_H

#include "fixed_ints.h"
#include "bitmap_group_cache.h"
#include "bitmap_group_window.h"
#include "screen_rect.h"

class t_creature_array;
class t_creature_stack;

// The images for the luck are among these too.
extern t_bitmap_group_cache const k_morale_icons_44;
extern t_bitmap_group_cache const k_morale_icons_34;

class t_morale_icon_display : public t_bitmap_group_window
{
public:
	t_morale_icon_display(t_screen_rect const& rect, t_window* parent, i32 morale);

	void set_value(i32 morale);
};

// Shows the morale of one stack of an army.
class t_morale_icon_window : public t_morale_icon_display
{
public:
	t_morale_icon_window(t_screen_rect const& rect, t_window* parent);

	void set_creature(t_creature_stack const* creature, t_creature_array const* army);
	void update();

protected:
	t_creature_array const* m_army;
	t_creature_stack const* m_creature;
};

#endif
