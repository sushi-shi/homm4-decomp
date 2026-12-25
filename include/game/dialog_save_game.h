// The dialog that chooses the name under which a game is saved.
#ifndef DIALOG_SAVE_GAME_H
#define DIALOG_SAVE_GAME_H

#include "counted_ptr.h"
#include "dialog_file.h"

class t_text_edit_window;

class t_dialog_save_game : public t_dialog_file
{
public:
	t_dialog_save_game(t_window* parent);

	// With the folder and the extension.
	std::string get_file_name() const;

protected:
	void         name_finished(t_text_edit_window* window);
	virtual void finish();
	void         name_change(t_text_edit_window* window);
	void         save_click(t_button* button);
	virtual void select_file(t_file_dialog_data& data);

	t_counted_ptr<t_text_edit_window> m_edit_window;
	t_button*                         m_save_button;
}; // SIZE(t_dialog_save_game, 0x130)

#endif
