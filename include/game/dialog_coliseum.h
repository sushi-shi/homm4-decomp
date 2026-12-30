// The dialog of the coliseum, where one hero of the army is chosen to fight against
// the creature that is shown.
#ifndef DIALOG_COLISEUM_H
#define DIALOG_COLISEUM_H

#include <string>
#include <vector>

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "window.h"

class t_adv_coliseum;
class t_adventure_frame;
class t_creature_icon_window;
class t_creature_stack;
class t_hero;
class t_text_window;

// A hero of the army in the dialog.
struct t_coliseum_hero
{
	t_hero*     hero;
	bool        can_fight;
	std::string help_text;
}; // SIZE(t_coliseum_hero, 0x18)

class t_dialog_coliseum : public t_window, public t_adventure_frame_listener
{
public:
	enum t_result // what run_modal() returns; the names are ours
	{
		k_result_cancel,
		k_result_ok
	};

	t_dialog_coliseum(t_adventure_frame* frame, t_adv_coliseum* coliseum, std::vector<t_coliseum_hero> const& heroes);
	// Evidence: 0x006a1cd0 sets the virtual tables, a generated one does not
	~t_dialog_coliseum() // written out
	{
	}

	t_hero* get_hero() const
	{
		return m_hero;
	}

	virtual void close_dialog();

protected:
	void cancel_clicked();
	void hero_selection_change(t_creature_stack* stack);
	void ok_clicked();

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_adv_coliseum*              m_coliseum;
	t_text_window*               m_creature_text;
	t_creature_icon_window*      m_creature_window;
	int                          m_unknown_e0; // Dead in retail (never used): neither the debug build nor Complete names it
	t_hero*                      m_hero;       // the selected one
}; // SIZE(t_dialog_coliseum, 0xe8)

#endif
