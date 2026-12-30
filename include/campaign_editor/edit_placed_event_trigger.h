#ifndef EDIT_PLACED_EVENT_TRIGGER_H
#define EDIT_PLACED_EVENT_TRIGGER_H

class CWnd;
class t_edit_adv_object_context;
class t_editor_placed_event_trigger;

// Shows the properties of the object in a dialog. True if the object was changed.
bool edit_placed_event_trigger(CWnd* parent, t_editor_placed_event_trigger& object, t_edit_adv_object_context const& context);

#endif
