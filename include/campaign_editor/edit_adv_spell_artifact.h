#ifndef EDIT_ADV_SPELL_ARTIFACT_H
#define EDIT_ADV_SPELL_ARTIFACT_H

class CWnd;
class t_edit_adv_object_context;
class t_editor_adv_spell_artifact;

// Shows the properties of the object in a dialog. True if the object was changed.
//
// Evidence: the object stands at 0x004e9af0, between edit_adv_object_palette_dialog and
// edit_adventure_map; the name of the file is ours, after its neighbours, and the function
// has the name of the file.
bool edit_adv_spell_artifact(CWnd* parent, t_editor_adv_spell_artifact& object, t_edit_adv_object_context const& context);

#endif
