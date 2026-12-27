#ifndef EDIT_OBELISK_H
#define EDIT_OBELISK_H

class CWnd;
class t_edit_adv_object_context;
class t_editor_obelisk;

// Shows the properties of the object in a dialog. True if the object was changed.
//
// Evidence: the object stands at 0x00527d00, between edit_linked_object and edit_obelisk_marker;
// the name of the file is ours, after its neighbours, and the function has the name of the file.
bool edit_obelisk(CWnd* parent, t_editor_obelisk& object, t_edit_adv_object_context const& context);

#endif
