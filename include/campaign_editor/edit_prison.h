#ifndef EDIT_PRISON_H
#define EDIT_PRISON_H

class CWnd;
class t_edit_adv_object_context;
class t_editor_prison;

// Shows the properties of the object in a dialog. True if the object was changed.
//
// Evidence: the object stands at 0x0052c490, between edit_placed_event_trigger and edit_quest_site;
// the name of the file is ours, after its neighbours, and the function has the name of the file.
bool edit_prison(CWnd* parent, t_editor_prison& object, t_edit_adv_object_context const& context);

#endif
