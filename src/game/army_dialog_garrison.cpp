#include "precompiled.h"
#include "army_dialog_garrison.h"
#include "adv_artifact_pile.h"
#include "adventure_frame.h"
#include "army.h"
#include "creature_array_window.h"
#include "ownable_garrisonable_adv_object.h"

#include "va.h"

VA(0x005398a0, 0x103)
t_army_dialog_garrison::t_army_dialog_garrison(t_ownable_garrisonable_adv_object* garrison, t_army* army,
                                               t_adventure_frame* frame, t_creature_array* creatures, int slot)
	: t_army_dialog_base(garrison, army, frame, slot), m_garrison(garrison)
{
	create_buttons();
	create_creature_windows();
	create_icons();
	create_text_boxes();
	check_for_allied();
	if (!m_garrison->can_remove_garrison())
	{
		m_creature_window->set_allow_drags(false);
		if (m_army_window.get() != 0)
			m_army_window->set_allow_drags(false);
	}
	if (slot < 0)
		select_leader();
	else if (m_creatures == creatures)
		m_creature_window->select_creature(slot);
	else
		m_army_window->select_creature(slot);
}

// In front of the garrison, else where the army stands, else anywhere near.
VA(0x00539d70, 0x1a0)
void t_army_dialog_garrison::get_artifact_pile_position(t_adv_map_point&                    point,
                                                        t_counted_ptr<t_adv_artifact_pile>& pile)
{
	t_adv_map_point position;

	if (m_garrison->get_trigger_cell(position)
	    && t_adv_artifact_pile::is_good_creation_point(position, pile, m_garrison->get_map()))
	{
		point = position;
		return;
	}
	if (m_army != 0 && m_army->is_on_map()
	    && t_adv_artifact_pile::is_good_creation_point(m_army->get_position(), pile, m_garrison->get_map()))
	{
		point = m_army->get_position();
		return;
	}
	if (!t_adv_artifact_pile::scan_for_good_creation_point(*m_garrison, *m_garrison, point, pile))
		point = position;
}

VA(0x00539f10, 0x28)
bool t_army_dialog_garrison::is_restricted(bool army) const
{
	if (!army && !m_garrison->can_remove_garrison())
		return true;
	return t_army_dialog_base::is_restricted(army);
}
