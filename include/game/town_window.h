// The window of a town: its picture, where a click on a building does what the building is
// for, and the armies in it.
#ifndef TOWN_WINDOW_H
#define TOWN_WINDOW_H

#include "adventure_frame_listener.h"
#include "army.h"
#include "bitmap_group.h"
#include "bitmap_layer_cache_window.h"
#include "bitmap_layer_window.h"
#include "blended_bitmap_window.h"
#include "button.h"
#include "cached_ptr.h"
#include "chat_window.h"
#include "counted_ptr.h"
#include "creature_array_window.h"
#include "creature_detail_display.h"
#include "creature_type.h"
#include "material_display.h"
#include "network_message_processor.h"
#include "text_window.h"
#include "timed_callback.h"
#include "toggle_button.h"
#include "town_building.h"
#include "window.h"

#include <bitset>
#include <list>
#include <map>
#include <set>
#include <vector>

class t_adventure_frame;
class t_external_string;
class t_idle_processor;
class t_progress_handler;
class t_town;
class t_town_list_window;

extern t_external_string const k_buy_building_not_owner;
extern t_external_string const k_buy_creatures_not_owner;

// Images that have to stay in the memory.
class t_bitmap_group_array : public std::vector<t_cached_ptr<t_bitmap_group> >
{
}; // SIZE(t_bitmap_group_array, 0x10)

class t_town_window : public t_window, public t_network_message_processor, public t_adventure_frame_listener
{
public:
	struct t_dwelling_icon
	{
		t_counted_ptr<t_bitmap_layer_cache_window> portrait;
		t_creature_type                            creature;
		t_button*                                  button; // NULL if the image has no place for it
		t_counted_ptr<t_bitmap_layer_window>       inset;
		t_counted_ptr<t_text_window>               text; // the number of creatures
	}; // SIZE(t_dwelling_icon, 0x14)

	t_town_window(t_town* town, t_army* army, t_adventure_frame* frame);
	virtual ~t_town_window();

	void               cancel_divide_mode();
	void               do_fade(); // the next step of all buildings that appear or vanish
	t_adventure_frame* get_adventure_frame() const
	{
		return m_frame;
	}
	t_counted_ptr<t_army> get_trading_army(t_town* town); // the visiting one
	virtual bool          menu_click(int item);
	virtual bool          process_message(t_counted_ptr<t_network_message> message);
	void                  set_trading_army(t_town* town, t_counted_ptr<t_army> army);
	void                  trigger_temporary_army_events(); // of all armies that visited a town while the window was open
	void                  update_creature_windows();
	void                  update_materials();
	void                  update_nobility_display();

	virtual void close_dialog();
	virtual void on_materials_changed();
	virtual void on_towns_changed();

protected:
	enum
	{
		k_dwelling_icon_count = 6
	};

	bool           add_animation(t_town_building building); // false if the building does not move
	void           blacksmith(t_button* button);
	void           build_all();
	void           build_ship(t_button* button);
	void           buy_building(t_button* button);
	void           buy_creatures(t_button* button, t_creature_type type);
	void           caravan_create();
	void           caravan_handle_arrivals();
	void           caravan_view();
	void           castle(t_button* button);
	void           check_for_grail();
	void           choose_lord();
	void           close_click(t_button* button);
	void           close_garrison_window();
	void           create_army(); // of the creatures that visit the town
	void           create_building_image(t_town_building building, int height);
	void           create_building_windows();
	void           create_buildings();
	void           create_buttons();
	void           create_creature_detail();
	void           create_dwelling_icons();
	void           create_garrison_window();
	void           creature_double_click(t_creature_array_window* window, int slot);
	void           creature_portal_click(t_button* button);
	void           describe_building(t_button* button, t_town_building building);
	void           describe_treasury(t_button* button);
	void           display_caravan_window();
	void           display_growth_breakdown_window(t_button* button, t_town_building building);
	void           divide_clicked(t_button* button);
	void           enter_town();
	void           fade_in(t_town_building building, bool at_once);
	t_screen_point get_interface_origin() const; // in this window
	int            get_load_time(t_town* town);
	int            get_recruitment_discount() const; // in percent
	void           hire_hero(t_button* button);
	virtual bool   key_down(t_key_event event);
	bool           local_player_owns_town() const;
	void           mage_guild(t_button* button);
	void           mana_vortex(t_button* button);
	void           marketplace();
	void           menu_buy_building();
	void           move_down_click(t_button* button);
	void           move_up_click(t_button* button);
	virtual void   on_close();
	void           prison(t_button* button);
	void           seminary(t_button* button);
	void           set_detail_mode(bool shows_text);
	void           set_dwelling_icons();
	void           set_new_town(t_town* town, t_progress_handler* handler);
	void           set_town(t_town* town);
	void           setup_temp_army();
	void           show_icon_detail(t_button* button);
	void           show_text_detail(t_button* button);
	void           skeleton_transformer(t_button* button);
	void           town_menu(t_button* button);
	void           university(t_button* button);
	void           close_with_dialogs(); // one dialog after the other, then the window; the name is ours

	t_counted_ptr<t_army>                             m_army; // that visits the town
	t_bitmap_group_array                              m_unknown_d4; // Dead in retail (never used): the constructor shows it, nothing names it
	t_idle_processor*                                 m_animator;
	t_counted_ptr<t_window>                           m_building_animations[k_town_building_count];
	t_counted_ptr<t_button>                           m_building_buttons[k_town_building_count];
	t_counted_ptr<t_bitmap_layer_window>              m_building_highlights[k_town_building_count];
	t_counted_ptr<t_blended_bitmap_window>            m_building_shadows[k_town_building_count];
	t_counted_ptr<t_blended_bitmap_window>            m_building_images[k_town_building_count];
	t_counted_ptr<t_chat_window>                      m_chat_window;
	std::set<t_town*>                                 m_checked_for_grail; // where the player has read about the grail that he carries
	t_timed_callback                                  m_close_callback;
	t_creature_detail_display                         m_creature_detail;
	t_bitmap_layer_window*                            m_icon_detail;
	t_bitmap_layer_window*                            m_text_detail;
	std::bitset<k_town_building_count>                m_visible_buildings;
	t_dwelling_icon                                   m_dwelling_icons[k_dwelling_icon_count];
	t_counted_ptr<t_creature_array_window>            m_garrison_window;
	t_counted_ptr<t_window>                           m_highlight_animations[k_town_building_count];
	t_cached_ptr<t_bitmap_group>                      m_highlight_bitmaps;
	std::set<t_town_building>                         m_appearing_buildings;
	std::set<t_town_building>                         m_vanishing_buildings;
	t_cached_ptr<t_bitmap_group>                      m_interface_bitmaps;
	t_window*                                         m_interface_window;
	bool                                              m_is_army_selected; // not the garrison
	t_cached_ptr<t_bitmap_group>                      m_layout;
	t_counted_ptr<t_window>                           m_lord_border;
	t_counted_ptr<t_button>                           m_lord_button;
	t_counted_ptr<t_bitmap_layer_window>              m_lord_portrait;
	t_material_display                                m_material_display;
	t_counted_ptr<t_button>                           m_move_down_button;
	t_counted_ptr<t_button>                           m_move_up_button;
	t_cached_ptr<t_bitmap_group>                      m_creature_rings;
	bool                                              m_shows_text_detail;
	t_counted_ptr<t_bitmap_layer_window>              m_single_border; // of a garrison that stands alone
	t_counted_ptr<t_toggle_button>                    m_divide_button;
	t_counted_ptr<t_army>                             m_temporary_army; // takes the creatures that leave the garrison
	t_cached_ptr<t_bitmap_group>                      m_backdrop;
	t_counted_ptr<t_bitmap_layer_window>              m_backdrop_window;
	t_window_list                                     m_backdrop_layers;
	t_town*                                           m_town;
	t_town_list_window*                               m_town_list;
	t_counted_ptr<t_text_window>                      m_town_name_window;
	std::map<t_town*, t_counted_ptr<t_army> >         m_visiting_armies; // of the towns that were shown before
	t_counted_ptr<t_creature_array_window>            m_visiting_army_window;
}; // SIZE(t_town_window, 0x6f0)

bool check_garrison_space(t_town* town, t_creature_type creature); // tells the player if there is none

#endif
