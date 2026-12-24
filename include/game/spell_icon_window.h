// The picture of a spell, with the spell's help.
//
// Evidence: the constructor (0x00863a50) has the members.
#ifndef SPELL_ICON_WINDOW_H
#define SPELL_ICON_WINDOW_H

#include "bitmap_layer_cache_window.h"
#include "screen_rect.h"
#include "spell.h"

struct t_mouse_event;

class t_spell_icon_window : public t_bitmap_layer_cache_window
{
public:
	t_spell_icon_window(t_spell spell, t_screen_rect const& rect, t_window* parent);

	virtual void right_button_up(t_mouse_event const& event);
	t_spell      get_spell() const
	{
		return m_spell;
	}
	void         set_spell(t_spell spell);

protected:
	int     m_size;
	t_spell m_spell;
};

#endif
