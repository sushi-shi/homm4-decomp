#ifndef CREATE_EDITOR_ARTIFACT_H
#define CREATE_EDITOR_ARTIFACT_H

#include <memory>

#include "editor_artifact.h"

class CWnd;

// Lets the user choose an artifact, and the spell of a scroll. Null if a dialog was canceled.
//
// Evidence: the name of the file stands in the type information of its dialog's class. The names
// of the functions are ours: that of the file, as with the game's dialogs.
std::auto_ptr<t_editor_artifact> create_editor_artifact(CWnd* parent, t_artifact_slot slot, bool one_handed_only,
                                                        t_artifact_type selected_type);

inline std::auto_ptr<t_editor_artifact> create_editor_artifact(CWnd* parent, t_artifact_slot slot = k_artifact_slot_none,
                                                               t_artifact_type selected_type = k_artifact_none)
{
	return create_editor_artifact(parent, slot, false, selected_type);
}

// These ask for a number as well.
std::auto_ptr<t_editor_artifact> create_editor_artifact(CWnd* parent, int& amount);
bool edit_editor_artifact(CWnd* parent, std::auto_ptr<t_editor_artifact>& artifact, int& amount); // false if canceled

#endif
