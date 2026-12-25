// The base of the dialogs with a text, buttons and icons:
//
//	           m_title, on the banner
//	+-------------------------------------+
//	|       m_text, on its background     |
//	|     window    window    window      |  m_display_windows, in one line or more,
//	|     caption   caption   caption     |  each line with its m_captions
//	|          button    button           |  m_buttons
//	+-------------------------------------+
//
// open() finds out how large the dialog must be, so nothing has a place before.
#ifndef BASIC_DIALOG_H
#define BASIC_DIALOG_H

#include "bitmap_group.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "creature_type.h"
#include "dialog_box.h"
#include "material.h"
#include "pixel_24.h"
#include "spell.h"
#include "text_window.h"

#include <list>
#include <string>

class t_artifact;
class t_bitmap_group_cache;
class t_creature_array;
class t_creature_stack;
class t_external_string;
class t_font;
class t_hero;
class t_material_array;
struct t_skill;

// The side of a dialog that lies at the point where it opens, and the side on which the windows of
// a row stand in line.
enum t_vertical_alignment
{
	k_align_top,
	k_align_center,
	k_align_bottom
};

class t_basic_dialog : public t_dialog_box
{
public:
	explicit t_basic_dialog(t_window* parent);

	void add_artifact(t_artifact const& artifact, int count, bool show_frame);
	void add_attack(int amount);
	void add_button(t_button* button);
	void add_cancel_button();
	void add_close_button(t_button* button, int result);
	void add_creature(t_creature_stack const& stack, bool show_approximate_number);
	void add_creature(t_creature_type type, int count, bool show_approximate_number);
	void add_creature_icon(t_creature_stack const& stack, std::string const& text, std::string const& help_text);
	void add_creature_icon(t_creature_type type, std::string const& text, std::string const& help_text);
	void add_creatures(t_creature_array const& creatures, bool show_approximate_number);
	void add_damage(int minimum, int maximum, bool is_percentage);
	void add_defense(int amount);
	// Either all windows have a caption or none: the captions are counted from the left.
	void add_display_window(t_window* window, std::string const& caption);
	void add_experience(int amount);
	void add_experience(int experience, t_hero* hero);
	void add_experience_icon();
	void add_hit_points(int amount, bool is_percentage);
	void add_luck(int amount);
	void add_mana(int amount);
	void add_material(t_material material, int count, bool show_sign, bool per_day);
	void add_materials(t_material_array const& materials, bool show_sign);
	void add_morale(int amount);
	void add_movement(int amount);
	void add_ok_button();
	void add_skill(t_skill const& skill, bool show_frame);
	void add_speed(int amount);
	void add_spell(t_spell spell, bool show_frame);
	void add_spell_points(int amount);
	void clear_default_result();
	void close_click(t_button* button);
	void close_click_result(t_button* button, int result);
	void close_with_default_result();
	// With sizes each window and its caption get only as much room as they need, else all of them
	// as much as the widest one.
	void open(bool with_sizes = false);
	void open(t_screen_point point, bool center_horizontal = true, t_vertical_alignment vertical_alignment = k_align_bottom,
	          bool with_sizes = false)
	{
		open(point, get_parent()->get_client_rect(), center_horizontal, vertical_alignment, with_sizes);
	}
	void open(t_screen_point point, t_screen_rect const& limits, bool center_horizontal,
	          t_vertical_alignment vertical_alignment, bool with_sizes);
	void set_color(t_pixel_24 color);
	// The answer if the game closes the dialog itself, such as when the time of a turn is over.
	void set_default_result(int result);
	void set_drop_shadow(bool enabled, t_pixel_24 color);
	void set_font(t_cached_ptr<t_font> font);
	void set_text(std::string const& text, t_justification justification = k_justify_center);
	void set_title(std::string const& title);

protected:
	void add_statistic(std::string const& icon_name, int amount, std::string const& name, bool is_percentage);
	void arrange_all(t_screen_rect const& size, bool with_sizes, t_screen_rect const& limits);
	void create_title();

	bool                                      m_has_default_result;
	int                                       m_default_result;
	t_window_list                             m_buttons;
	t_pixel_24                                m_color;
	t_pixel_24                                m_drop_shadow_color;
	bool                                      m_has_drop_shadow;
	t_window_list                             m_display_windows;
	t_cached_ptr<t_font>                      m_font;
	t_window_list                             m_captions;
	t_counted_ptr<t_text_window>              m_title;
	t_counted_ptr<t_bitmap_layer_window>      m_title_window;
	t_cached_ptr<t_bitmap_group>              m_title_bitmaps;
	t_counted_ptr<t_window_background>        m_text_background;
	t_counted_ptr<t_text_window>              m_text;
}; // SIZE(t_basic_dialog, 0x14c)

extern t_bitmap_group_cache    k_stat_icons_82;
extern t_external_string const k_text_damage;
extern t_external_string const k_text_hit_points;
extern t_external_string const k_text_spell_points;

#endif
