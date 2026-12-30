// The base of the dialogs that load and save a game: a list of the files and folders in one folder.
#ifndef DIALOG_FILE_H
#define DIALOG_FILE_H

#include <string>
#include <time.h>
#include <vector>

#include "bitmap_group.h"
#include "button_group.h"
#include "cached_ptr.h"
#include "saved_game_header.h"
#include "text_window.h"
#include "window.h"

class t_scrollbar;

struct t_file_dialog_data
{
	bool                is_directory;
	std::string         name; // without the extension
	time_t              time; // of the last change
	t_saved_game_header header;
}; // SIZE(t_file_dialog_data, 0xcc)

class t_dialog_file : public t_window
{
public:
	enum t_result // what run_modal() returns; the names are ours
	{
		k_result_cancel,
		k_result_ok // a file to load or to save
	};

protected:
	// The texts stand twice: on the line as it is and on the selected one.
	struct t_file_button
	{
		t_toggle_button* button;
		t_text_window*   name;
		t_text_window*   selected_name;
		t_text_window*   time;
		t_text_window*   selected_time;
	};

	t_dialog_file(t_cached_ptr<t_bitmap_group> bitmaps, t_window* parent);

	void cancel_click(t_button* button);
	void create_buttons(t_window* parent, t_screen_point offset);
	void create_title(std::string const& title);
	void double_click(t_button* button, int number);
	void file_scroll(t_scrollbar* scrollbar, int position);
	void file_selected(t_button* button, int number);
	// Ends the dialog with the selected file.
	virtual void finish() = 0;
	void         read_directory(std::string const& path);
	virtual void select_file(t_file_dialog_data& data) = 0;

	t_window*                       m_background;
	t_screen_point                  m_offset; // from the coordinates of the image to those of the background
	t_cached_ptr<t_bitmap_group>    m_bitmaps;
	t_button_group                  m_button_group;
	t_button*                       m_cancel_button;
	std::vector<t_file_button>      m_file_buttons;
	std::vector<t_file_dialog_data> m_files;
	std::string                     m_folder;
	t_scrollbar*                    m_scrollbar;
	int                             m_selected_file;
	int                             m_first_file; // in the first line
}; // SIZE(t_dialog_file, 0x128)

#endif
