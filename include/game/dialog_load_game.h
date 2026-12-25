// The dialog that chooses the saved game to load.
#ifndef DIALOG_LOAD_GAME_H
#define DIALOG_LOAD_GAME_H

#include "dialog_file.h"

class t_dialog_load_game : public t_dialog_file
{
public:
	t_dialog_load_game(t_window* parent, bool is_network_game);

	// With the folder and the extension.
	std::string                get_file_name() const;
	std::string                get_full_name() const;
	t_saved_game_header const& get_header() const;

protected:
	virtual void finish();
	void         load_click(t_button* button);
	virtual void select_file(t_file_dialog_data& data);

	t_button* m_load_button;
	bool      m_is_network_game; // Dead in retail (never read)
}; // SIZE(t_dialog_load_game, 0x130)

#endif
