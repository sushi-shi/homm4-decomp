// The first menu of the game, and how a game starts.
//
// Partial: the functions that other units call.
#ifndef MAIN_MENU_H
#define MAIN_MENU_H

#include <streambuf>

#include "counted_ptr.h"
#include "game_application.h"
#include "network_message_processor.h"
#include "window.h"

class t_adventure_map;
class t_campaign_file_header;
class t_campaign_file_ref;
class t_carryover_data;
class t_memory_buffer;
class t_sound_cache;
template <class t_type>
class t_owned_ptr;

struct t_player_setup;

enum t_difficulty;
enum t_expansion_version;

extern t_sound_cache const k_main_menu_music;

// Tells the player that the file of the map or campaign cannot be read.
void file_open_failure(t_campaign_file_ref const& file);

class t_main_menu : public t_window, public t_network_message_processor
{
public:
	t_main_menu(t_window* parent);
	virtual ~t_main_menu();

	virtual bool key_down(t_key_event event);
	virtual bool key_press(char key);
	void         process_command_line(t_game_application::t_argument_map const& arguments);
	virtual bool process_message(t_counted_ptr<t_network_message> message);

protected:
	virtual bool menu_click(int item);
	virtual void on_size_change(t_screen_rect const& rect);

private:
	// One of the five lines of the menu.
	struct t_item
	{
		t_item();

		void set_selected(bool is_selected);

		int  unknown_00;
		int  unknown_04; // a button
		bool unknown_08; // true if the button stays as it is when the line is selected
		int  unknown_0c;
		int  unknown_10;
	};

	int    unknown_0c8[5]; // two counted pointers with something behind each, and a number or pointer
	t_item unknown_0dc[5];
	int    unknown_140[7];
};

t_counted_ptr<t_adventure_map> read_game_file(t_window* parent, t_campaign_file_header& header,
                                              t_campaign_file_ref const& file, int scenario, t_difficulty difficulty,
                                              t_player_setup* setups, int turn_duration,
                                              t_counted_ptr<t_carryover_data> carryover, bool guards_can_move, bool unknown);
// The result is 0 if the player has changed his mind.
t_counted_ptr<t_adventure_map> read_network_game(t_window* parent, unsigned long player_id, std::streambuf& stream,
                                                 t_owned_ptr<t_memory_buffer>& buffer);
t_counted_ptr<t_adventure_map> read_new_game(t_window* parent);
t_counted_ptr<t_adventure_map> read_next_scenario(t_window* parent, t_adventure_map& map, bool* is_finished);
t_counted_ptr<t_adventure_map> read_restarted_game(t_window* parent, t_adventure_map* map);
t_counted_ptr<t_adventure_map> read_saved_game(t_window* parent);
void                           set_local_player(unsigned long player_id, t_counted_ptr<t_adventure_map> map);
bool                           start_new_campaign(t_counted_ptr<t_adventure_map>& map, t_expansion_version version);
void                           verify_external_strings();

#endif
