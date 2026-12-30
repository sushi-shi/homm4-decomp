#ifndef EDIT_ADV_OBJECT_H
#define EDIT_ADV_OBJECT_H

class CWnd;
class t_edit_adv_object_context;
class t_editor_adv_object;

// Shows the properties of an object of the map in the dialog of its class. True if the object
// was changed.
bool edit_adv_object(CWnd* parent, t_editor_adv_object& object, t_edit_adv_object_context const& context);

#endif
