#ifndef EDIT_ADVENTURE_MAP_H
#define EDIT_ADVENTURE_MAP_H

class CWnd;
class t_edit_script_context_info;
class t_editor_adventure_map;

// Shows the properties of the map in a dialog. True if the map was changed. A map of a campaign has
// a page more, for the artifacts that heroes take from one map into the next.
bool edit_adventure_map(CWnd* parent, t_editor_adventure_map& map, t_edit_script_context_info const& context,
                        bool has_carryover);

#endif
