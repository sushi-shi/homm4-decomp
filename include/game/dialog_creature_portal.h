// Hiring creatures through the creature portal of a town: a button for every kind
// that the portal can bring.
#ifndef DIALOG_CREATURE_PORTAL_H
#define DIALOG_CREATURE_PORTAL_H

#include "bitmap_group.h"
#include "button_group.h"
#include "cached_ptr.h"
#include "creature_type.h"
#include "recruit_dialog.h"

class t_adventure_frame;
class t_button;
class t_material_array;
class t_town;

class t_dialog_creature_portal : public t_recruit_dialog
{
public:
	t_dialog_creature_portal(t_window* parent, t_adventure_frame* frame, t_town* town, t_material_array const& funds,
	                         int discount);

protected:
	void select_creature(t_button* button, t_creature_type type);

	t_town*                      m_town;
	t_cached_ptr<t_bitmap_group> m_button_bitmaps;
	t_button_group               m_buttons;
	int                          m_discount; // in percent
}; // SIZE(t_dialog_creature_portal, 0x1e0)

#endif
