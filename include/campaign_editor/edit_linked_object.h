#ifndef EDIT_LINKED_OBJECT_H
#define EDIT_LINKED_OBJECT_H

class CWnd;
class t_edit_adv_object_context;
class t_editor_linked_object;

// Shows the properties of the object in a dialog. True if the object was changed.
bool edit_linked_object(CWnd* parent, t_editor_linked_object& object, t_edit_adv_object_context const& context);

#endif
