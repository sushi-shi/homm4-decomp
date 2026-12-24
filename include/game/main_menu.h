// The first menu of the game, and how a game starts.
//
// Partial: the functions that other units call.
#ifndef MAIN_MENU_H
#define MAIN_MENU_H

#include <streambuf>

#include "counted_ptr.h"

class t_adventure_map;
class t_campaign_file_ref;
class t_memory_buffer;
class t_sound_cache;
class t_window;
template <class t_type>
class t_owned_ptr;

enum t_expansion_version;

extern t_sound_cache const k_main_menu_music;

// Tells the player that the file of the map or campaign cannot be read.
void file_open_failure(t_campaign_file_ref const& file);

// The result is 0 if the player has changed his mind.
t_counted_ptr<t_adventure_map> read_network_game(t_window* parent, unsigned long player_id, std::streambuf& stream,
                                                 t_owned_ptr<t_memory_buffer>& buffer);
t_counted_ptr<t_adventure_map> read_new_game(t_window* parent);
t_counted_ptr<t_adventure_map> read_restarted_game(t_window* parent, t_adventure_map* map);
t_counted_ptr<t_adventure_map> read_saved_game(t_window* parent);
void                           set_local_player(unsigned long player_id, t_counted_ptr<t_adventure_map> map);
bool                           start_new_campaign(t_counted_ptr<t_adventure_map>& map, t_expansion_version version);
void                           verify_external_strings();

#endif
