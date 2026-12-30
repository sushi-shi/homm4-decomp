#ifndef EDIT_SCHOOL_H
#define EDIT_SCHOOL_H

class CWnd;
class t_edit_adv_object_context;
class t_editor_school_base;

// Shows the properties of the object in a dialog. True if the object was changed.
bool edit_school(CWnd* parent, t_editor_school_base& object, t_edit_adv_object_context const& context);

#endif
