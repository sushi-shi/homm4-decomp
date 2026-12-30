#include "stdafx.h"

#include "artifact_backpack_dialog.h"

t_artifact_backpack_dialog_base::t_artifact_backpack_dialog_base(t_editor_army_stack const& stack)
{
	i32 count = stack.get_artifact_count();
	i32 i;

	m_artifact_copies.reserve(count);
	for (i = 0; i < count; i++)
	{
		t_shared_ptr<t_editor_artifact> artifact(stack.get_artifact(i).clone());

		m_artifact_copies.push_back(artifact);
	}
}

t_artifact_backpack_dialog::t_artifact_backpack_dialog(UINT id, CWnd* parent, t_editor_army_stack& stack)
	: t_artifact_backpack_dialog_base(stack),
	  t_artifact_list_dialog(m_artifact_copies),
	  m_stack(stack),
	  m_modified(false)
{
	create(id, parent);
}

t_artifact_backpack_dialog::~t_artifact_backpack_dialog()
{
}

void t_artifact_backpack_dialog::apply()
{
	if (!have_artifacts_changed())
		return;
	m_modified = true;
	m_stack.set_artifacts(m_artifact_copies);
}

BOOL t_artifact_backpack_dialog::OnInitDialog()
{
	m_modified = false;
	return t_artifact_list_dialog::OnInitDialog();
}

bool t_artifact_backpack_dialog::have_artifacts_changed() const
{
	i32 count = m_stack.get_artifact_count();
	i32 i;

	if (m_artifact_copies.size() != count)
		return true;
	for (i = 0; i < count; i++)
	{
		if (!(*m_artifact_copies[i] == m_stack.get_artifact(i)))
			return true;
	}
	return false;
}
