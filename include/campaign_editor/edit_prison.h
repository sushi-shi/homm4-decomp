#ifndef EDIT_PRISON_H
#define EDIT_PRISON_H

class CWnd;
class t_edit_adv_object_context;
class t_editor_prison;

// Shows the properties of the object in a dialog. True if the object was changed.
bool edit_prison(CWnd* parent, t_editor_prison& object, t_edit_adv_object_context const& context);

#endif
