// The dialog of the creatures of a garrison, or of the army that visits it.
#ifndef ARMY_DIALOG_GARRISON_H
#define ARMY_DIALOG_GARRISON_H

#include "army_dialog_base.h"

class t_adventure_frame;
class t_army;
class t_creature_array;
class t_ownable_garrisonable_adv_object;

class t_army_dialog_garrison : public t_army_dialog_base
{
public:
	t_army_dialog_garrison(t_ownable_garrisonable_adv_object* garrison, t_army* army, t_adventure_frame* frame,
	                       t_creature_array* creatures, int slot);

protected:
	virtual void get_artifact_pile_position(t_adv_map_point& point, t_counted_ptr<t_adv_artifact_pile>& pile);
	virtual bool is_restricted(bool army) const;

	t_ownable_garrisonable_adv_object* m_garrison;
}; // SIZE(t_army_dialog_garrison, 0x30c)

#endif
