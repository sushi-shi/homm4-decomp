#include "precompiled.h"

#include "adv_object_palette_metagroup_page.h"

#include <memory>
#include <string>

#include "adv_object_palette.h"
#include "adv_object_palette_group.h"
#include "adv_object_palette_metagroup.h"
#include "campaign_editor_strings.h"
#include "edit_adv_object_palette_dialog.h"
#include "editor_layout.h"
#include "list_box_editor.h"

namespace editor
{

// The list of the palettes of a group. The key that opens an item opens the dialog for the palette.
class t_adv_object_palette_listbox : public t_list_box_editor
{
public:
	t_adv_object_palette_listbox(t_adv_object_palette_listbox_client* client)
		: m_client(client)
	{
	}

	void OnItemAdded(i32 nIndexNewItem) override;
	void OnItemMoved(i32 nOldIndex, i32 nNewIndex, bool WasDragged) override;
	bool OnItemDelete(i32 nIndexToBeDeleted) override;
	bool StartEditing() override;

private:
	t_adv_object_palette_listbox_client* m_client;
};

// The list of the groups.
class t_adv_object_palette_group_listbox : public t_list_box_editor
{
public:
	t_adv_object_palette_group_listbox(t_adv_object_palette_group_listbox_client* client)
		: m_client(client)
	{
	}

	bool DeleteItem(i32 nItem) override;
	void OnItemAdded(i32 nIndexNewItem) override;
	void OnItemMoved(i32 nOldIndex, i32 nNewIndex, bool WasDragged) override;
	bool OnItemDelete(i32 nIndexToBeDeleted) override;

	// A double-click or a character typed without Ctrl opens a palette. Groups have no such dialog.
	bool StartEditing() override;

private:
	t_adv_object_palette_group_listbox_client* m_client;
};

void t_adv_object_palette_listbox::OnItemAdded(i32 nIndexNewItem)
{
	m_client->on_inserted(*this, nIndexNewItem);
	t_list_box_editor::OnItemAdded(nIndexNewItem);
}

void t_adv_object_palette_listbox::OnItemMoved(i32 nOldIndex, i32 nNewIndex, bool WasDragged)
{
	m_client->on_moved(*this, nOldIndex, nNewIndex);
	t_list_box_editor::OnItemMoved(nOldIndex, nNewIndex, WasDragged);
}

bool t_adv_object_palette_listbox::OnItemDelete(i32 nIndexToBeDeleted)
{
	bool result = t_list_box_editor::OnItemDelete(nIndexToBeDeleted);

	if (result)
		m_client->on_removing(*this, nIndexToBeDeleted);
	return result;
}

bool t_adv_object_palette_listbox::StartEditing()
{
	i32 index = GetListBoxPtr()->selected();

	if (index != -1)
		m_client->on_edit(*this, index);
	return true;
}

bool t_adv_object_palette_group_listbox::DeleteItem(i32 nItem)
{
	bool result = t_list_box_editor::DeleteItem(nItem);

	if (result)
		m_client->on_removed(*this, nItem);
	return result;
}

void t_adv_object_palette_group_listbox::OnItemAdded(i32 nIndexNewItem)
{
	m_client->on_inserted(*this, nIndexNewItem);
	t_list_box_editor::OnItemAdded(nIndexNewItem);
}

void t_adv_object_palette_group_listbox::OnItemMoved(i32 nOldIndex, i32 nNewIndex, bool WasDragged)
{
	m_client->on_moved(*this, nOldIndex, nNewIndex);
	t_list_box_editor::OnItemMoved(nOldIndex, nNewIndex, WasDragged);
}

bool t_adv_object_palette_group_listbox::OnItemDelete(i32 nIndexToBeDeleted)
{
	bool result = t_list_box_editor::OnItemDelete(nIndexToBeDeleted);

	if (result)
		m_client->on_removing(*this, nIndexToBeDeleted);
	return result;
}

bool t_adv_object_palette_group_listbox::StartEditing()
{
	return false;
}

t_adv_object_palette_metagroup_page::t_adv_object_palette_metagroup_page(t_adv_object_palette_metagroup& metagroup,
                                                                         std::function<void()> reset_handler)
	: Page(IDD_OBJECT_PALETTES), m_metagroup(metagroup), m_reset_handler(std::move(reset_handler))
{
	m_palette_listbox.reset(new t_adv_object_palette_listbox(this));
	m_group_listbox.reset(new t_adv_object_palette_group_listbox(this));
	translate_dialog(*this);
	m_group_listbox->on_select([this] { on_group_selected(); });
	onClick(IDC_RESET_PALETTES, &t_adv_object_palette_metagroup_page::on_reset_button_clicked);
}

t_adv_object_palette_metagroup_page::~t_adv_object_palette_metagroup_page() = default;

void t_adv_object_palette_metagroup_page::on_edit(t_adv_object_palette_listbox&, i32 index)
{
	t_adv_object_palette_group&      group = m_metagroup.get_group(m_selected_group);
	t_edit_adv_object_palette_dialog dialog(group.get_palette(index));

	dialog.run();
}

void t_adv_object_palette_metagroup_page::on_inserted(t_adv_object_palette_listbox&, i32 index)
{
	t_adv_object_palette_group& group = m_metagroup.get_group(m_selected_group);
	std::string                 name = m_palette_listbox->GetListBoxPtr()->itemText(index);

	std::unique_ptr<t_adv_object_palette> palette(new t_adv_object_palette(name));

	group.insert(index, std::move(palette));
}

void t_adv_object_palette_metagroup_page::on_inserted(t_adv_object_palette_group_listbox&, i32 index)
{
	std::string name = m_group_listbox->GetListBoxPtr()->itemText(index);

	std::unique_ptr<t_adv_object_palette_group> group(new t_adv_object_palette_group(name));

	m_metagroup.insert(index, std::move(group));
	m_selected_group = index;
	on_palettes_changed();
}

void t_adv_object_palette_metagroup_page::on_moved(t_adv_object_palette_listbox&, i32 old_index, i32 new_index)
{
	t_adv_object_palette_group& group = m_metagroup.get_group(m_selected_group);

	group.move(old_index, new_index);
}

// The original does not say here which group is selected now. The user goes on with the palettes of the one that moved.
void t_adv_object_palette_metagroup_page::on_moved(t_adv_object_palette_group_listbox&, i32 old_index, i32 new_index)
{
	m_metagroup.move(old_index, new_index);
	m_selected_group = new_index;
}

// The original leaves the palettes of the removed group in the other list if the next group has the same number, and works
// with the palettes of the next group then, also with some that it does not have. So here the list is always filled again.
void t_adv_object_palette_metagroup_page::on_removed(t_adv_object_palette_group_listbox&, i32 index)
{
	if (index >= m_group_listbox->GetListBoxPtr()->count())
		index--;
	m_group_listbox->GetListBoxPtr()->select(index);
	m_selected_group = -1;
	on_group_selected();
	if (index == -1)
		on_palettes_changed();
}

void t_adv_object_palette_metagroup_page::on_removing(t_adv_object_palette_listbox&, i32 index)
{
	t_adv_object_palette_group& group = m_metagroup.get_group(m_selected_group);

	group.remove(index);
}

void t_adv_object_palette_metagroup_page::on_removing(t_adv_object_palette_group_listbox&, i32 index)
{
	m_metagroup.remove(index);
}

dialogs::Dialog& t_adv_object_palette_metagroup_page::groups() const
{
	return *m_group_listbox;
}

dialogs::Dialog& t_adv_object_palette_metagroup_page::palettes() const
{
	return *m_palette_listbox;
}

void t_adv_object_palette_metagroup_page::onInit()
{
	m_selected_group = -1;
	Page::onInit();
	m_group_listbox->Initialize(*this, IDC_PALETTE_GROUPS);
	m_group_listbox->SetWindowText(k_palette_group_listbox_str);
	m_palette_listbox->Initialize(*this, IDC_PALETTES);
	m_palette_listbox->SetWindowText(k_palette_listbox_str);
	on_groups_changed();
}

void t_adv_object_palette_metagroup_page::on_group_selected()
{
	i32 index = m_group_listbox->GetListBoxPtr()->selected();

	if (index < m_metagroup.get_group_count() && index != m_selected_group)
	{
		m_selected_group = index;
		on_palettes_changed();
	}
}

// Fills the list of the groups again and selects the first.
void t_adv_object_palette_metagroup_page::on_groups_changed()
{
	m_group_listbox->GetListBoxPtr()->clear();

	i32 count = m_metagroup.get_group_count();

	if (count > 0)
	{
		dialogs::List* listbox = m_group_listbox->GetListBoxPtr();

		for (i32 i = 0; i < count; i++)
			listbox->add(m_metagroup.get_group(i).get_name());
		listbox->select(0);
		m_selected_group = 0;
	}
	else
		m_selected_group = -1;
	m_group_listbox->update();
	on_palettes_changed();
}

// Fills the list of the palettes again. Without a selected group it is not shown.
void t_adv_object_palette_metagroup_page::on_palettes_changed()
{
	m_palette_listbox->GetListBoxPtr()->clear();
	if (m_selected_group >= 0 && m_selected_group < m_metagroup.get_group_count())
	{
		m_palette_listbox->show();

		t_adv_object_palette_group& group = m_metagroup.get_group(m_selected_group);
		i32                         count = group.get_palette_count();

		if (count > 0)
		{
			dialogs::List* listbox = m_palette_listbox->GetListBoxPtr();

			for (i32 i = 0; i < count; i++)
				listbox->add(group.get_palette(i).get_name());
		}
	}
	else
		m_palette_listbox->show(false);
	m_palette_listbox->update();
}

void t_adv_object_palette_metagroup_page::on_reset_button_clicked()
{
	m_reset_handler();
	on_groups_changed();
}

}
