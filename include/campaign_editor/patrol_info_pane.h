#ifndef PATROL_INFO_PANE_H
#define PATROL_INFO_PANE_H

#include <memory>

#include "dialog_template_data.h"

class t_editor_patrol_info;
class t_editor_patroller;

// The part of a dialog that says how an army on the map patrols.
//
// Evidence: the class's name stands in the type information. The names of the file and of the
// members are ours.
class t_patrol_info_pane : public CDialog
{
public:
	t_patrol_info_pane(CWnd* parent, t_editor_patroller& patroller);

	// Gives the army what the controls show. True if that changes it.
	bool apply();

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg void on_custom_patrol_clicked();
	afx_msg void on_type_clicked();
	DECLARE_MESSAGE_MAP()

private:
	enum
	{
		k_no_type = -1 // no button is pressed, for DDX_Radio; the name is ours
	};

	std::auto_ptr<t_editor_patrol_info> get_patrol_info() const; // NULL without a patrol of its own
	void                                enable_controls(bool enable);
	void                                show_radius(bool show);
	void                                update_controls();

	t_editor_patroller& m_patroller;
	t_dialog_template   m_dialog_template;
	bool                m_is_custom;
	CButton             m_custom_button;
	CStatic             m_type_label;
	int                 m_type; // the index of the button: t_editor_patrol_info::t_type, or k_no_type
	CButton             m_guard_button;
	CButton             m_wander_button;
	CStatic             m_radius_label;
	CSliderCtrl         m_radius_slider;
	CStatic             m_radius_text;
	CStatic             m_min_radius_text;
	CStatic             m_max_radius_text;
};

#endif
