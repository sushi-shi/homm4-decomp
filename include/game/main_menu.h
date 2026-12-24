// The main menu.
#ifndef MAIN_MENU_H
#define MAIN_MENU_H

class t_campaign_file_ref;
class t_sound_cache;

extern t_sound_cache const k_main_menu_music;

// Tells the player that the file of the map or campaign cannot be read.
void file_open_failure(t_campaign_file_ref const& file);

#endif
