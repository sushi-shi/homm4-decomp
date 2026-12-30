// Asks for the password of a saved game, either a new one or the one that was given before.
//
// Evidence: the names of the functions are those of homm4-symbols.
#ifndef DIALOG_PASSWORD_H
#define DIALOG_PASSWORD_H

#include <string>

#include "bitmap_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "player_color.h"
#include "text_edit_window.h"
#include "window.h"

class t_dialog_password : public t_window
{
public:
	enum t_result // what run_modal() returns; the names are ours
	{
		k_result_given_up = -1, // by another player, for whose password the game waits
		k_result_cancel,
		k_result_ok
	};

	t_dialog_password(bool is_new, t_player_color color, t_window* parent);
	virtual ~t_dialog_password();

	std::string get_password() const
	{
		return m_password;
	}

	void close_with_result(int result);

private:
	void cancel_clicked();
	void ok_clicked();

	t_cached_ptr<t_bitmap_group>      m_bitmaps;
	std::string                       m_password;
	t_counted_ptr<t_text_edit_window> m_password_edit;
}; // SIZE(t_dialog_password, 0xe0)

#endif
