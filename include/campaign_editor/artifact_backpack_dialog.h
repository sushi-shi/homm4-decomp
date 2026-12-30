// The list of the artifacts that a stack of an army carries. It works on a copy until apply().
//
// Evidence: both classes are in the type information. The names of the members and of the file are
// ours.
#ifndef ARTIFACT_BACKPACK_DIALOG_H
#define ARTIFACT_BACKPACK_DIALOG_H

#include "artifact_list_dialog.h"
#include "editor_army_stack.h"

// The copy exists before the dialog, which refers to it.
class t_artifact_backpack_dialog_base
{
protected:
	t_artifact_backpack_dialog_base(t_editor_army_stack const& stack);

	t_editor_army_stack::t_artifact_vector m_artifact_copies;
}; // SIZE(t_artifact_backpack_dialog_base, 0x10)

class t_artifact_backpack_dialog : private t_artifact_backpack_dialog_base, public t_artifact_list_dialog
{
public:
	t_artifact_backpack_dialog(UINT id, CWnd* parent, t_editor_army_stack& stack);
	~t_artifact_backpack_dialog();

	void apply();
	bool is_modified() const
	{
		return m_modified;
	}

protected:
	virtual BOOL OnInitDialog();

private:
	bool have_artifacts_changed() const;

	t_editor_army_stack& m_stack;
	bool                 m_modified;
}; // SIZE(t_artifact_backpack_dialog, 0x130)

#endif
