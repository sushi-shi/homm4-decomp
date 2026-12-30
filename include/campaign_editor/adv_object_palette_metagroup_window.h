// The window with the palettes of objects: a tab for each group.
//
// Evidence: the names of the classes are in the type information; the names of the members are
// ours. The functions stand in the executable in the order of the alphabet, and the names keep to
// that.
#ifndef ADV_OBJECT_PALETTE_METAGROUP_WINDOW_H
#define ADV_OBJECT_PALETTE_METAGROUP_WINDOW_H

#include "adv_object_palette_metagroup.h"
#include "owned_ptr.h"

class t_editor_adv_object;

class t_adv_object_palette_metagroup_window : public CWnd, private t_adv_object_palette_metagroup_viewer
{
public:
	t_adv_object_palette_metagroup_window(CWnd* parent, t_adv_object_palette_metagroup& metagroup);
	virtual ~t_adv_object_palette_metagroup_window();

	t_editor_adv_object const* get_selected_object() const; // null for none

protected:
	afx_msg void on_select_group(NMHDR* header, LRESULT* result);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	DECLARE_MESSAGE_MAP()

private:
	class t_tab_ctrl;

	void         insert_group(t_adv_object_palette_group& group, int index);
	void         insert_groups();
	virtual void on_clearing(t_adv_object_palette_metagroup& metagroup);
	virtual void on_destroyed(t_adv_object_palette_metagroup& metagroup);
	virtual void on_moving_palette_group(t_adv_object_palette_metagroup& metagroup, int old_index,
	                                     int new_index);
	virtual void on_palette_group_inserted(t_adv_object_palette_metagroup& metagroup, int index);
	virtual void on_palette_group_moved(t_adv_object_palette_metagroup& metagroup, int old_index,
	                                    int new_index);
	virtual void on_removing_palette_group(t_adv_object_palette_metagroup& metagroup, int index);
	virtual void on_replaced(t_adv_object_palette_metagroup& metagroup);
	virtual void on_replacing(t_adv_object_palette_metagroup& metagroup);
	void         remove_group(int index);
	void         remove_groups();
	void         select_group(int index);

	t_adv_object_palette_metagroup& m_metagroup;
	t_owned_ptr<t_tab_ctrl>         m_tab_ctrl;
}; // SIZE(t_adv_object_palette_metagroup_window, 0x48)

#endif
