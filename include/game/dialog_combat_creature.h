// The popup with everything about a creature in a battle: its portrait, its
// numbers and the spells on it.
#ifndef DIALOG_COMBAT_CREATURE_H
#define DIALOG_COMBAT_CREATURE_H

#include "bitmap_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "popup_window.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "skill_icon.h"
#include "spell.h"
#include "text_window.h"

#include <string>
#include <vector>

class t_battlefield;
class t_button;
class t_combat_creature;
class t_luck_icon_window;
class t_morale_icon_window;
class t_scrollbar;
class t_spell_icon_window;

class t_dialog_combat_creature : public t_popup_window
{
public:
	// The popup stands within `area`, twice as far from the right side as from the left one.
	// Nothing reads `point`, where the player has clicked.
	t_dialog_combat_creature(t_combat_creature const* creature, t_counted_ptr<t_battlefield> battlefield,
	                         t_screen_point const& point, t_window* parent, t_screen_rect const& area);

	virtual void on_close();

protected:
	virtual bool children_handle_mouse(); // the scroll bars of the spells work while the popup is open

	enum
	{
		k_skill_count = 5,
		k_spell_icon_count = 4 // of the curses and of the blessings; a scroll bar shows the others
	};

	void      close_click(t_button* button);
	t_window* create_bitmap(char const* name); // the whole layer, at its own place
	void      create_spells(t_combat_creature const* creature);
	void      create_stats_icons();
	void      create_stats_text(t_combat_creature const* creature);
	// The name is that of the layer that gives the place of the text. The font has the height of
	// the layer if `height` is 0.
	void create_text(char const* name, std::string const& text, t_justification justification);
	void create_text_window(char const* name, std::string const& text, int height, t_justification justification,
	                        std::string const& help);
	void show_blessed_spells(t_scrollbar* scrollbar, int row);
	void show_cursed_spells(t_scrollbar* scrollbar, int row);

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_window*                    m_background;
	t_counted_ptr<t_battlefield> m_battlefield;
	std::vector<t_spell>         m_blessed_spells;
	t_spell_icon_window*         m_cursed_icons[k_spell_icon_count];
	std::vector<t_spell>         m_cursed_spells;
	t_spell_icon_window*         m_blessed_icons[k_spell_icon_count];
	t_luck_icon_window*          m_luck_icon;
	t_morale_icon_window*        m_morale_icon;
	t_screen_point               m_origin; // of the background within the popup
	t_counted_ptr<t_skill_icon>  m_skill_icons[k_skill_count];
}; // SIZE(t_dialog_combat_creature, 0x140)

#endif
