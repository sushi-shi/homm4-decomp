// The window with the spells of a mage guild: an index of two pages, and a page with the details of one spell and the heroes
// who know it.
//
// Evidence: the name of k_spell_frames is a guess (another one with that name is the static data of basic_dialog.cpp).
#ifndef MAGE_GUILD_WINDOW_H
#define MAGE_GUILD_WINDOW_H

#include <vector>

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "bitmap_group_cache.h"
#include "button_cache.h"
#include "cached_ptr.h"
#include "external_string.h"
#include "font.h"
#include "pointer_cache.h"
#include "screen_point.h"
#include "spell.h"
#include "window.h"
#include "window_rect.h"

class t_army;
class t_bitmap_layer;
class t_bitmap_layer_cache_window;
class t_bitmap_layer_window;
class t_blended_bitmap_window;
class t_button;
class t_creature_array;
class t_hero;
class t_spell_icon_window;
class t_text_window;
class t_town;

extern t_pointer_cache<t_font> k_script_font;
extern t_bitmap_group_cache    k_spell_frames;
extern t_button_cache          k_spellbook_index_button;
extern t_external_string       k_text_cost;

class t_mage_guild_window : public t_window, public t_adventure_frame_listener
{
public:
	t_mage_guild_window(t_town const* town, t_army const* army, t_window* parent, t_adventure_frame* frame);

	virtual void close_dialog();

protected:
	enum
	{
		k_hero_window_count = 5,
		k_page_count = 2
	};

	struct t_hero_window
	{
		t_bitmap_layer_window*       frame;
		t_bitmap_layer_cache_window* portrait;
		t_text_window*               text;
	};

	void change_spell_set_visibility(bool visible); // of the page m_page
	void close_click(t_button* button);
	void create_buttons(t_screen_point origin);
	void create_detail_page();
	void create_hero_icons();
	void create_labels();
	void create_spell_icons();
	void index_click(t_button* button);
	void last_hero_click(t_button* button);
	void last_page_click(t_button* button);
	void last_spell_click(t_button* button);
	void next_hero_click(t_button* button);
	void next_page_click(t_button* button);
	void next_spell_click(t_button* button);
	void scroll_hero_list(int index);
	void set_hero_list(t_creature_array const& creatures);
	void spell_click(t_button* button, t_spell spell);

	t_army const*                m_army; // the visiting one, or 0
	t_cached_ptr<t_bitmap_group> m_background_bitmaps;
	t_cached_ptr<t_bitmap_group> m_bitmaps;
	int                          m_page;
	t_spell                      m_spell;
	t_window*                    m_detail_window;
	t_cached_ptr<t_bitmap_group> m_frame_bitmaps;
	t_hero_window                m_hero_windows[k_hero_window_count];
	t_window*                    m_index_window;
	t_cached_ptr<t_bitmap_layer> m_spell_bitmap;
	t_blended_bitmap_window*     m_silhouette_window;
	t_button*                    m_last_hero_button;
	t_button*                    m_last_page_button;
	t_button*                    m_last_spell_button;
	int                          m_description_height;
	t_button*                    m_next_hero_button;
	t_button*                    m_next_page_button;
	t_button*                    m_next_spell_button;
	t_spell_icon_window*         m_spell_icon;
	t_bitmap_layer_window*       m_spell_frame;
	t_bitmap_layer_window*       m_spell_name_background;
	t_text_window*               m_spell_name;
	t_text_window*               m_description;
	t_text_window*               m_flavor_text;
	std::vector<t_spell>         m_spells; // sorted by name
	t_town const*                m_town;
	std::vector<t_hero const*>   m_heroes; // who know the spell
	int                          m_first_hero;
	t_window_list                m_spell_buttons[k_page_count];
	t_window_list                m_spell_names[k_page_count];
	t_window_list                m_level_texts[k_page_count];
	t_window_list                m_level_backgrounds[k_page_count];
	t_window_list                m_spell_backgrounds[k_page_count];
	t_window_list                m_spell_frames[k_page_count];
};

#endif
