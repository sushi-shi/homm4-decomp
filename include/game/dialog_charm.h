// The dialog that says which creatures join an army through charm or, for gold, through diplomacy.
#ifndef DIALOG_CHARM_H
#define DIALOG_CHARM_H

#include <string>

#include "bitmap_group.h"
#include "cached_ptr.h"
#include "skill.h"
#include "window.h"

class t_button;
class t_creature_array;

class t_dialog_charm : public t_window
{
public:
	// The results of run_modal.
	enum t_result
	{
		k_result_close,
		k_result_ok, // takes the charmed creatures only
		k_result_buy
	};

	t_dialog_charm(t_creature_array const& diplomacy_creatures, t_creature_array const& charmed_creatures,
	               t_skill_mastery diplomacy, t_skill_mastery charm, int funds, t_window* parent);

	int get_diplomacy_cost() const
	{
		return m_diplomacy_cost;
	}

protected:
	void add_creatures(t_window* parent, t_screen_point const& origin, t_creature_array const& creatures,
	                   std::string const& name);
	void buy_clicked(t_button* button);
	void close_clicked(t_button* button);
	void ok_clicked(t_button* button);
	void set_charm(t_window* parent, t_screen_point const& origin, t_creature_array const& creatures, t_skill_mastery mastery,
	               bool has_diplomacy);
	void set_diplomacy(t_window* parent, t_screen_point const& origin, t_creature_array const& creatures,
	                   t_skill_mastery mastery, int funds, bool has_charm);
	void set_primary_text(t_window* parent, t_screen_point const& origin, t_creature_array const& diplomacy_creatures,
	                      t_creature_array const& charmed_creatures);

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	int                          m_diplomacy_cost;
}; // SIZE(t_dialog_charm, 0xd0)

#endif
