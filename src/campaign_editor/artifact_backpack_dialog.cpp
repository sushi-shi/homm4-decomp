#include "stdafx.h"

#include "artifact_backpack_dialog.h"

VA(0x00450e50, 0x19f)
t_artifact_backpack_dialog_base::t_artifact_backpack_dialog_base(t_editor_army_stack const& stack)
{
	int count = stack.get_artifact_count();
	int i;

	m_artifact_copies.reserve(count);
	for (i = 0; i < count; i++)
	{
		t_shared_ptr<t_editor_artifact> artifact(stack.get_artifact(i).clone());

		m_artifact_copies.push_back(artifact);
	}
}

VA(0x00451010, 0x80)
t_artifact_backpack_dialog::t_artifact_backpack_dialog(UINT id, CWnd* parent, t_editor_army_stack& stack)
	: t_artifact_backpack_dialog_base(stack),
	  t_artifact_list_dialog(m_artifact_copies),
	  m_stack(stack),
	  m_modified(false)
{
	create(id, parent);
}

VA(0x004510b0, 0xac)
t_artifact_backpack_dialog::~t_artifact_backpack_dialog()
{
}

VA(0x00451160, 0xae)
void t_artifact_backpack_dialog::apply()
{
	if (!have_artifacts_changed())
		return;
	m_modified = true;
	m_stack.set_artifacts(m_artifact_copies);
}

VA(0x00451210, 0xc)
BOOL t_artifact_backpack_dialog::OnInitDialog()
{
	m_modified = false;
	return t_artifact_list_dialog::OnInitDialog();
}

bool t_artifact_backpack_dialog::have_artifacts_changed() const
{
	int count = m_stack.get_artifact_count();
	int i;

	if (m_artifact_copies.size() != count)
		return true;
	for (i = 0; i < count; i++)
	{
		if (!(*m_artifact_copies[i] == m_stack.get_artifact(i)))
			return true;
	}
	return false;
}
