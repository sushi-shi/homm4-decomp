// The page of the dialog for the tool bars on which the user changes the palettes of objects: one
// list with the groups of palettes and one with the palettes of the chosen group.
//
// Evidence: the names of the classes are in the type information. The names of the functions are
// ours; the functions stand in the executable in the order of the alphabet, and the names here keep
// to that.
#ifndef ADV_OBJECT_PALETTE_METAGROUP_PAGE_H
#define ADV_OBJECT_PALETTE_METAGROUP_PAGE_H

#include "dialog_template_data.h"
#include "handler.h"
#include "owned_ptr.h"

class t_adv_object_palette_group_listbox;
class t_adv_object_palette_listbox;
class t_adv_object_palette_metagroup;

// Learns what the user does with the list of groups.
class t_adv_object_palette_group_listbox_client
{
public:
	virtual void on_inserted(t_adv_object_palette_group_listbox& listbox, int index) = 0;
	virtual void on_moved(t_adv_object_palette_group_listbox& listbox, int old_index, int new_index) = 0;
	virtual void on_removed(t_adv_object_palette_group_listbox& listbox, int index) = 0;
	virtual void on_removing(t_adv_object_palette_group_listbox& listbox, int index) = 0;

protected:
	~t_adv_object_palette_group_listbox_client()
	{
	}
}; // SIZE(t_adv_object_palette_group_listbox_client, 0x4)

// Learns what the user does with the list of palettes.
class t_adv_object_palette_listbox_client
{
public:
	virtual void on_edit(t_adv_object_palette_listbox& listbox, int index) = 0;
	virtual void on_inserted(t_adv_object_palette_listbox& listbox, int index) = 0;
	virtual void on_moved(t_adv_object_palette_listbox& listbox, int old_index, int new_index) = 0;
	virtual void on_removing(t_adv_object_palette_listbox& listbox, int index) = 0;

protected:
	~t_adv_object_palette_listbox_client()
	{
	}
}; // SIZE(t_adv_object_palette_listbox_client, 0x4)

class t_adv_object_palette_metagroup_page : public CPropertyPage,
                                            private t_adv_object_palette_listbox_client,
                                            private t_adv_object_palette_group_listbox_client
{
public:
	// The handler reads the palettes of the program again.
	t_adv_object_palette_metagroup_page(t_adv_object_palette_metagroup& metagroup, t_handler reset_handler);
	virtual ~t_adv_object_palette_metagroup_page();

	virtual void on_edit(t_adv_object_palette_listbox& listbox, int index);
	virtual void on_inserted(t_adv_object_palette_listbox& listbox, int index);
	virtual void on_inserted(t_adv_object_palette_group_listbox& listbox, int index);
	virtual void on_moved(t_adv_object_palette_listbox& listbox, int old_index, int new_index);
	virtual void on_moved(t_adv_object_palette_group_listbox& listbox, int old_index, int new_index);
	virtual void on_removed(t_adv_object_palette_group_listbox& listbox, int index);
	virtual void on_removing(t_adv_object_palette_listbox& listbox, int index);
	virtual void on_removing(t_adv_object_palette_group_listbox& listbox, int index);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	afx_msg void on_group_selected();
	afx_msg void on_reset_button_clicked();

	DECLARE_MESSAGE_MAP()

private:
	enum
	{
		k_no_group = -1 // is selected; the name is ours
	};

	void on_groups_changed();
	void on_palettes_changed();

	t_adv_object_palette_metagroup&                 m_metagroup;
	t_handler                                       m_reset_handler;
	t_dialog_template                               m_dialog_template;
	t_owned_ptr<t_adv_object_palette_listbox>       m_palette_listbox;
	t_owned_ptr<t_adv_object_palette_group_listbox> m_group_listbox;
	int                                             m_selected_group; // or k_no_group
}; // SIZE(t_adv_object_palette_metagroup_page, 0xac)

#endif
