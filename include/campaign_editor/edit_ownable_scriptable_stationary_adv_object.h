#ifndef EDIT_OWNABLE_SCRIPTABLE_STATIONARY_ADV_OBJECT_H
#define EDIT_OWNABLE_SCRIPTABLE_STATIONARY_ADV_OBJECT_H

class CWnd;
class t_edit_adv_object_context;
class t_editor_ownable_scriptable_stationary_adv_object;

// Shows the properties of the object in a dialog. True if the object was changed.
bool edit_ownable_scriptable_stationary_adv_object(CWnd* parent, t_editor_ownable_scriptable_stationary_adv_object& object,
                                                   t_edit_adv_object_context const& context);

#endif
