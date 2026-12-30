#ifndef EDIT_ADV_SPELL_ARTIFACT_H
#define EDIT_ADV_SPELL_ARTIFACT_H

class CWnd;
class t_edit_adv_object_context;
class t_editor_adv_spell_artifact;

// Shows the properties of the object in a dialog. True if the object was changed.
bool edit_adv_spell_artifact(CWnd* parent, t_editor_adv_spell_artifact& object, t_edit_adv_object_context const& context);

#endif
