#ifndef EDIT_ARMY_H
#define EDIT_ARMY_H

class CWnd;
class t_edit_adv_object_context;
class t_editor_army;

// Shows the properties of the object in a dialog. True if the object was changed.
bool edit_army(CWnd* parent, t_editor_army& object, t_edit_adv_object_context const& context);

#endif
