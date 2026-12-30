#ifndef EDIT_OBELISK_MARKER_H
#define EDIT_OBELISK_MARKER_H

class CWnd;
class t_edit_adv_object_context;
class t_editor_obelisk_marker;

// Shows the properties of the object in a dialog. True if the object was changed.
bool edit_obelisk_marker(CWnd* parent, t_editor_obelisk_marker& object, t_edit_adv_object_context const& context);

#endif
