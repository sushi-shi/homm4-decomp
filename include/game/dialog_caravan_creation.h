// The dialog that sends a caravan to a town, or from it, and buys the creatures of
// the dwellings on the map.
//
// Evidence: the debug names give the nested types; the constructor (0x00687820) has
// the order of the members.
#ifndef DIALOG_CARAVAN_CREATION_H
#define DIALOG_CARAVAN_CREATION_H

#include <deque>
#include <list>
#include <vector>

#include "adv_object_list_image.h"
#include "adventure_frame_listener.h"
#include "adventure_map.h"
#include "adventure_path_finder.h"
#include "bool_array.h"
#include "cached_ptr.h"
#include "caravan.h"
#include "counted_ptr.h"
#include "creature_array.h"
#include "creature_array_wrapper.h"
#include "player.h"
#include "shared_ptr.h"
#include "window.h"

class t_adv_dwelling;
class t_army;
class t_bitmap_group;
class t_bitmap_layer_window;
class t_button;
class t_creature_array_window;
class t_creature_icon_window;
class t_micro_map_window;
class t_scrollbar;
class t_text_window;
class t_town;
class t_town_window;

class t_dialog_caravan_creation : public t_window, public t_adventure_frame_listener
{
public:
	enum t_result // what run_modal() returns; the names are ours
	{
		k_result_cancel,
		k_result_ok
	};

	struct t_location_ptr // a town or a dwelling
	{
		t_location_ptr(t_counted_ptr<t_town> new_town)
			: town(new_town.get()), is_town(true)
		{
		}
		t_location_ptr(t_counted_ptr<t_adv_dwelling> new_dwelling)
			: dwelling(new_dwelling.get()), is_town(false)
		{
		}

		operator t_adventure_object*();
		// Evidence: the debug build returned t_adventure_object*; on_towns_changed (0x68d570, not
		// in the debug build) takes the owner through the virtual base table of
		// t_owned_adv_object (+0x40, not +0x18).
		t_owned_adv_object* operator->();

		union
		{
			t_town*         town;
			t_adv_dwelling* dwelling;
		};
		bool is_town;
	}; // SIZE(t_location_ptr, 0x8)

	t_dialog_caravan_creation(t_adventure_map* map, t_town_window* town_window, t_adventure_frame* frame, t_town* town);

	bool init_dialog(); // false, after a message, if there is nothing to send or no place to send it to

	virtual void close_dialog();
	virtual void on_towns_changed(); // the towns have changed

protected:
	virtual bool key_down(t_key_event event);

private:
	enum
	{
		k_visible_count = 4
	};

	enum t_location_type
	{
		k_to_town, // from other places to the town of the dialog
		k_from_town,
		k_location_type_count
	};

	enum t_pathfind_result
	{
		k_reachable,
		k_blocked_by_enemy,
		k_unreachable
	};

	struct t_visible_location
	{
		int                                  index;
		t_counted_ptr<t_button>              button;
		t_counted_ptr<t_text_window>         name;
		t_counted_ptr<t_bitmap_layer_window> name_background;
		t_counted_ptr<t_bitmap_layer_window> highlighted_frame;
		t_counted_ptr<t_bitmap_layer_window> frame;
		t_counted_ptr<t_buffer_window>       picture;
		t_counted_ptr<t_micro_map_window>    map;
	}; // SIZE(t_visible_location, 0x20)

	void buy_clicked(t_button* button);
	void cancel_clicked(t_button* button);
	void caravan_creature_array_changed();
	void from_town_clicked(t_button* button);
	void location_clicked(t_button* button, int index);
	void move_caravan_clicked(t_button* button);
	void move_garrison_to_caravan_clicked(t_button* button);
	void move_single_to_caravan_clicked(t_button* button);
	void move_visiting_to_caravan_clicked(t_button* button);
	void ok_clicked(t_button* button);
	void scroll(t_scrollbar* scrollbar, int position);
	void send_clicked(t_button* button);
	void split_clicked(t_button* button);
	void to_town_clicked(t_button* button);

	void              cancel(); // gives the creatures back and closes the window
	void              cancel_split_mode();
	t_pathfind_result get_travel_time_from_origin(int index, int& days);
	t_pathfind_result get_travel_time_to_destination(int index, int& days);
	bool              remerge_caravan(); // gives the creatures back; false, after a message, if there is no place
	void              send_caravan(t_counted_ptr<t_caravan> caravan);
	void              send_current_caravan();
	void              set_location_type(t_location_type type);
	void              set_selection(int index);
	bool              setup_pathfinder(t_adventure_object* origin, t_adventure_path_finder& finder);
	void              show_location(int index, bool visible);
	bool              unselect(); // false if the player keeps the caravan that is not sent yet
	void              update_location(int index);
	void              update_text_and_creators();

	t_cached_ptr<t_bitmap_group>                        m_bitmaps;
	t_counted_ptr<t_button>                             m_buy_button;
	t_counted_ptr<t_creature_icon_window>               m_buy_portrait;
	t_counted_ptr<t_bitmap_layer_window>                m_buy_text_background;
	t_counted_ptr<t_text_window>                        m_buy_text;
	t_creature_array                                    m_caravan;
	t_counted_ptr<t_bitmap_layer_window>                m_caravan_ring_background;
	t_counted_ptr<t_text_window>                        m_caravan_text;
	t_counted_ptr<t_bitmap_layer_window>                m_caravan_text_background;
	t_counted_ptr<t_creature_array_window>              m_caravan_window;
	t_counted_ptr<t_bitmap_layer_window>                m_double_ring_background;
	t_counted_ptr<t_button>                             m_double_split_button;
	t_counted_ptr<t_button>                             m_from_town_button;
	t_counted_ptr<t_text_window>                        m_garrison_text;
	t_counted_ptr<t_bitmap_layer_window>                m_garrison_text_background;
	t_counted_ptr<t_creature_array_window>              m_garrison_window;
	t_adv_object_list_image                             m_image;
	t_location_type                                     m_location_type;
	std::vector<t_location_ptr>                         m_locations[k_location_type_count];
	t_adventure_map*                                    m_map;
	t_counted_ptr<t_button>                             m_move_caravan_button;
	t_counted_ptr<t_button>                             m_move_garrison_button;
	t_counted_ptr<t_button>                             m_move_single_button;
	t_counted_ptr<t_button>                             m_move_visiting_button;
	t_counted_ptr<t_button>                             m_unknown_1d8; // Dead in retail (never used): neither the debug build nor Complete names it
	t_bool_array                                        m_origin_is_enclosed; // no way leads out of the place; in step with m_locations[k_to_town]
	std::deque<t_shared_ptr<t_adventure_path_finder> >  m_origin_path_finders; // in step with it, too
	t_town_window*                                      m_town_window;
	std::list<t_counted_ptr<t_creature_array_wrapper> > m_path_armies; // empty; one walks for each path finder
	t_counted_ptr<t_scrollbar>                          m_scrollbar;
	int                                                 m_selection[k_location_type_count];
	t_counted_ptr<t_bitmap_layer_window>                m_single_ring_background;
	t_counted_ptr<t_button>                             m_single_split_button;
	t_counted_ptr<t_creature_array_window>              m_single_window;
	t_counted_ptr<t_army>                               m_temporary_army; // waits beside the town for creatures that leave it
	t_counted_ptr<t_bitmap_layer_window>                m_text_background;
	t_counted_ptr<t_text_window>                        m_text;
	t_counted_ptr<t_button>                             m_to_town_button;
	t_town*                                             m_town;
	bool                                                m_town_is_enclosed; // no way leads out of the town
	t_adventure_path_finder                             m_town_path_finder; // from the town
	t_counted_ptr<t_button>                             m_transport_button;
	t_visible_location                                  m_visible_locations[k_visible_count];
	t_counted_ptr<t_army>                               m_visiting_army;
	t_counted_ptr<t_creature_array_window>              m_visiting_window;
}; // SIZE(t_dialog_caravan_creation, 0x358)

#endif
