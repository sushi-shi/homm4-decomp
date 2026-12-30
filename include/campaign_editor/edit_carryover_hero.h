#ifndef EDIT_CARRYOVER_HERO_H
#define EDIT_CARRYOVER_HERO_H

class CWnd;
class t_edit_adv_object_context;
class t_editor_carryover_hero;

// Shows the properties of the object in a dialog. True if the object was changed.
bool edit_carryover_hero(CWnd* parent, t_editor_carryover_hero& object, t_edit_adv_object_context const& context);

#endif
