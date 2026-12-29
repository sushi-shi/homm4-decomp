// A spell that is cast at a place of the battlefield. While the player looks for the place, a
// shadow shows what the spell covers there.
#ifndef COMBAT_SPELL_CELL_TARGET_H
#define COMBAT_SPELL_CELL_TARGET_H

#include <string>

#include "abstract_combat_object.h"
#include "combat_spell.h"
#include "counted_ptr.h"
#include "map_point_2d.h"

class t_combat_spell_cell_target : public t_combat_spell
{
public:
	t_combat_spell_cell_target(t_battlefield& battlefield, t_spell spell);
	virtual ~t_combat_spell_cell_target();

	virtual bool            begin_casting();
	virtual void            begin_remote_casting(std::list<t_combat_target> const& targets);
	virtual bool            can_cast(t_screen_point const& point) const;
	virtual void            initiate_remote_casting();
	virtual t_mouse_window* mouse_move(t_screen_point const& point, std::string& help_text);
	virtual bool            left_click(t_screen_point const& point);

protected:
	virtual bool can_cast_here(t_map_point_2d const& cell, std::string* reason) const = 0;
	virtual int  get_footprint_size() const = 0; // in cells

	t_map_point_2d                          m_target_cell;
	t_counted_ptr<t_abstract_combat_object> m_target_shadow;
}; // SIZE(t_combat_spell_cell_target, 0x44)

#endif
