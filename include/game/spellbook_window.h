// The window that shows the spells a hero or a creature knows and those of its artifacts,
// and that casts one of them.
//
// Evidence: the names of the functions and their order are those of the debug build.
#ifndef SPELLBOOK_WINDOW_H
#define SPELLBOOK_WINDOW_H

#include "adventure_frame_listener.h"
#include "artifact_type.h"
#include "bitmap_group.h"
#include "button_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "screen_point.h"
#include "spell.h"
#include "string_vector.h"
#include "town_type.h"
#include "window.h"

#include <string>
#include <vector>

class t_abstract_creature;
class t_adventure_frame;
class t_artifact;
class t_artifact_icon;
class t_bitmap_layer;
class t_bitmap_layer_window;
class t_blended_bitmap_window;
class t_button;
class t_cached_grail_data_source;
class t_spell_icon_window;
class t_spellbook_detail_window;
class t_text_window;

// A spell of the book. An artifact pays for its spells itself: a potion with itself, the
// others with spell points.
struct t_spellbook_window_data
{
	t_spellbook_window_data(t_spell new_spell = k_spell_none);
	t_spellbook_window_data(t_spell new_spell, int new_spell_points, int new_max_spell_points, t_artifact_slot new_slot);
	t_spellbook_window_data(t_spell new_spell, int new_spell_points, int new_max_spell_points, int new_backpack_index);

	int             backpack_index; // of the artifact, or k_not_in_backpack
	bool            is_artifact;
	int             potion_count; // 0 if it is no potion
	t_artifact_slot slot;         // of the artifact, or -1
	t_spell         spell;
	int             spell_points; // of the artifact
	int             max_spell_points;
}; // SIZE(t_spellbook_window_data, 0x1c)

// Says which spells the book shows. This one takes all.
class t_spell_tester
{
public:
	virtual bool operator()(t_spell spell) const;
}; // SIZE(t_spell_tester, 0x4)

class t_spellbook_window : public t_window, public t_adventure_frame_listener
{
public:
	enum t_result // what run_modal() returns; the names are ours
	{
		k_result_close,
		k_result_cast
	};

	enum t_open_mode
	{
		k_open_all_spells,
		k_open_combat_spells,
		k_open_adventure_spells
	};

	t_spellbook_window(t_abstract_creature const* creature, t_window* parent, t_adventure_frame* frame,
	                   t_cached_grail_data_source const& grail_data, t_open_mode mode);

	void                     cast_spell_click(t_button* button, t_spellbook_window_data const* data);
	t_spellbook_window_data& get_selected_spell()
	{
		return m_selected_spell;
	}

	virtual void close_dialog();

protected:
	enum
	{
		k_spells_per_page = 12
	};

	enum t_tab
	{
		k_tab_damage,
		k_tab_curses,
		k_tab_blessings,
		k_tab_summoning,
		k_tab_all,
		k_tab_adventure,
		k_tab_combat,
		k_tab_items,
		k_tab_count
	};

	// What the page shows of a spell.
	struct t_spell_entry
	{
		t_button*            button;
		t_button*            information_button;
		t_spell_icon_window* spell_icon;
		t_artifact_icon*     artifact_icon;
		t_text_window*       name;
		t_text_window*       cost;
		t_window*            window;
	}; // SIZE(t_spell_entry, 0x1c)

	void         add_artifact(t_artifact const& artifact, t_artifact_slot slot, int backpack_index,
	                          t_spell_tester const& tester);
	void         add_artifacts(t_spell_tester const& tester);
	void         add_spells(t_spell_tester const& tester);
	void         adventure_spells_click(t_button* button);
	void         all_spells_click(t_button* button);
	void         blessings_click(t_button* button);
	void         close_click(t_button* button);
	void         combat_spells_click(t_button* button);
	void         create_buttons(t_screen_point origin);
	void         create_labels(t_screen_point origin);
	void         create_spell_icons(t_screen_point origin);
	void         curses_click(t_button* button);
	void         cycle_spell_tabs(bool backward);
	void         damage_spells_click(t_button* button);
	void         index_click(t_button* button);
	void         items_click(t_button* button);
	virtual bool key_down(t_key_event event);
	void         last_spell_click(t_button* button);
	void         next_spell_click(t_button* button);
	void         school_click(t_button* button, t_town_type school);
	void         scroll_spells(int index);
	void         set_spell_type(char const* name);
	void         spell_click(t_button* button, int index);
	void         summoning_click(t_button* button);

	t_cached_ptr<t_bitmap_group>         m_bitmaps;
	int                                  m_detail_index; // the first of the two spells with their descriptions
	t_abstract_creature const*           m_creature;
	t_spellbook_detail_window*           m_detail_windows[2];
	int                                  m_first_spell; // on the page
	t_cached_grail_data_source const&    m_grail_data;
	t_text_window*                       m_header;
	std::string                          m_header_text;
	t_button*                            m_index_button;
	t_window*                            m_index_window; // with the spells, without their descriptions
	t_button*                            m_last_button;
	t_button*                            m_next_button;
	t_spellbook_window_data              m_selected_spell;
	t_spell_entry                        m_spell_entries[k_spells_per_page];
	t_cached_ptr<t_bitmap_group>         m_spell_type_icons;
	t_bitmap_layer_window*               m_spell_type_icon;
	std::vector<t_spellbook_window_data> m_spells;
	t_button_group                       m_tabs;
	t_cached_ptr<t_bitmap_group>         m_frames;
	t_bitmap_layer_window*               m_frame_windows[k_spells_per_page];
	t_bitmap_layer_window*               m_charge_windows[k_spells_per_page];
	t_bitmap_layer_window*               m_cost_backgrounds[k_spells_per_page];
	t_bitmap_layer_window*               m_name_backgrounds[k_spells_per_page];
	t_bitmap_layer_window*               m_detail_backgrounds[2];
	t_text_window*                       m_detail_names[2];
	t_tab                                m_tab;
	bool                                 m_has_tab[k_tab_count];
}; // SIZE(t_spellbook_window, 0x38c)

// The description of a spell. There are two of them side by side.
class t_spellbook_detail_window : public t_window
{
public:
	t_spellbook_detail_window(t_screen_point point, t_abstract_creature const* creature, t_window* parent,
	                          t_spellbook_window* spellbook, t_cached_grail_data_source const& grail_data,
	                          t_window* name_background, t_text_window* name);

	void set_spell(t_spellbook_window_data const& data);

protected:
	void scroll_down(t_button* button);
	void scroll_up(t_button* button);
	void set_text_windows();

	t_artifact_icon*                  m_artifact_icon;
	t_window*                         m_name_background;
	t_cached_ptr<t_bitmap_group>      m_bitmaps;
	t_button*                         m_cast_button;
	t_abstract_creature const*        m_creature;
	int                               m_first_line; // of both texts, the help text comes first
	t_cached_ptr<t_bitmap_group>      m_frames;
	t_cached_grail_data_source const& m_grail_data;
	t_cached_ptr<t_bitmap_layer>      m_icon;
	t_blended_bitmap_window*          m_icon_window;
	int                               m_text_height;
	t_counted_ptr<t_button>           m_down_button;
	t_counted_ptr<t_button>           m_up_button;
	t_spellbook_window_data           m_spell;
	t_text_window*                    m_flavor_text;
	int                               m_unknown_124; // Dead in retail (never used): neither the debug build nor Complete names it
	t_spell_icon_window*              m_spell_icon;
	t_bitmap_layer_window*            m_frame;
	t_text_window*                    m_name;
	t_text_window*                    m_help_text;
	int                               m_text_width;
	t_spellbook_window*               m_spellbook;
	t_string_vector                   m_flavor_lines;
	t_string_vector                   m_help_lines;
}; // SIZE(t_spellbook_detail_window, 0x160)

#endif
