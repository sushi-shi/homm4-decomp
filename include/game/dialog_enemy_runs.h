// The question what to do with an enemy army that runs away from combat.
#ifndef DIALOG_ENEMY_RUNS_H
#define DIALOG_ENEMY_RUNS_H

#include "bitmap_group.h"
#include "cached_ptr.h"
#include "window.h"

class t_button;

class t_dialog_enemy_runs : public t_window
{
public:
	t_dialog_enemy_runs(t_window* parent);

	bool enemy_ran() const
	{
		return m_enemy_ran;
	}
	bool use_quick_combat() const
	{
		return m_use_quick_combat;
	}

protected:
	void fight_clicked(t_button* button);
	void quick_combat_clicked(t_button* button);
	void run_clicked(t_button* button);

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	bool                         m_enemy_ran;
	bool                         m_use_quick_combat;
}; // SIZE(t_dialog_enemy_runs, 0xd0)

#endif
