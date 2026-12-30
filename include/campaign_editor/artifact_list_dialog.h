// The list of the artifacts of an object, with buttons for new and removed ones. It stands inside
// of another dialog.
//
// Evidence: the class is in the type information. The names of the members and
// of the file are ours.
#ifndef ARTIFACT_LIST_DIALOG_H
#define ARTIFACT_LIST_DIALOG_H

#include <vector>

#include "dialog_template_data.h"
#include "editor_artifact.h"
#include "shared_ptr.h"

class t_artifact_list_dialog : public CDialog
{
public:
	typedef std::vector<t_shared_ptr<t_editor_artifact> > t_artifact_vector;

	t_artifact_list_dialog(t_artifact_vector& artifacts); // create() follows
	t_artifact_list_dialog(UINT id, CWnd* parent, t_artifact_vector& artifacts);
	~t_artifact_list_dialog();

protected:
	void create(UINT id, CWnd* parent);

	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void on_new_clicked();
	afx_msg void on_remove_clicked();
	afx_msg void on_remove_all_clicked();
	afx_msg void on_selection_changed();
	afx_msg int  OnVKeyToItem(UINT nKey, CListBox* pListBox, UINT nIndex);
	DECLARE_MESSAGE_MAP()

private:
	void fill_list();

	t_artifact_vector& m_artifacts;
	t_dialog_template  m_dialog_template;
	CListBox           m_artifact_list;
	CButton            m_remove_button;
	CButton            m_remove_all_button;
}; // SIZE(t_artifact_list_dialog, 0x118)

#endif
