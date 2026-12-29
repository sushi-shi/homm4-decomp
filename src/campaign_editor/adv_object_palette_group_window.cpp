#include "stdafx.h"

#include "adv_object_palette_group_window.h"

#include <memory>
#include <stdexcept>
#include <utility>

#include "adv_object_palette.h"
#include "adv_object_palette_window.h"
#include "constructor_failure.h"

namespace
{

char const k_registry_section[] = "adv_object_palette";
char const k_registry_entry[] = "bar";

}

VA(0x0042b4a0, 0x196)
t_adv_object_palette_group_window::t_adv_object_palette_group_window(CWnd*                       parent,
                                                                     t_adv_object_palette_group& group)
	: m_group(group)
{
	if (!Create(parent, WS_CHILD | WS_VISIBLE | SEC_OBS_VERT | SEC_OBS_ANIMATESCROLL))
		throw t_constructor_failure<t_adv_object_palette_group_window>();
	ModifyStyleEx(0, WS_EX_CLIENTEDGE);
	m_font.CreateStockObject(DEFAULT_GUI_FONT);
	insert_palettes();

	int bar = AfxGetApp()->GetProfileInt(k_registry_section, k_registry_entry, 0);

	if (GetBarCount() <= bar)
		bar = 0;
	if (GetBarCount() != 0)
		ActivateBar(bar);
	m_group.add_viewer(this);
}

VA(0x0042b930, 0x151)
t_adv_object_palette_group_window::~t_adv_object_palette_group_window()
{
	on_clearing(m_group);
	m_group.remove_viewer(this);
}

// Chosen for the match, not proven: compare end() on the left.
//
// Evidence: the first operand at 0x42badf holds the end pointer.
VA(0x0042ba90, 0x66)
t_editor_adv_object const* t_adv_object_palette_group_window::get_selected_object() const
{
	t_window_map::const_iterator window = m_windows.find(&GetActiveBar());

	if (m_windows.end() == window)
		return NULL;
	return window->second->get_selected_object();
}

VA(0x0042bb00, 0xc8)
void t_adv_object_palette_group_window::on_clearing(t_adv_object_palette_group& group)
{
	for (int count = GetBarCount(); count != 0; count--)
		RemoveBar(0);
	m_windows.clear();
}

VA(0x0042bbd0, 0x12)
void t_adv_object_palette_group_window::on_moving_palette(t_adv_object_palette_group& group, int old_index,
                                                          int new_index)
{
	on_removing_palette(group, old_index);
}

VA(0x0042bbf0, 0x2bb)
void t_adv_object_palette_group_window::on_palette_inserted(t_adv_object_palette_group& group, int index)
{
	t_adv_object_palette&                     palette = m_group.get_palette(index);
	t_shared_ptr<t_adv_object_palette_window> window(new t_adv_object_palette_window(this, palette));
	SECBar*                                   bar;

	window->ModifyStyleEx(WS_EX_CLIENTEDGE, 0);
	if (index == GetBarCount())
		bar = AddBar(window.get(), palette.get_name().c_str(), TRUE);
	else
		bar = InsertBar(index, window.get(), palette.get_name().c_str(), TRUE);
	if (bar == NULL)
		throw std::runtime_error("");
	try
	{
		bar->SetFont(&m_font);
		m_windows.insert(std::make_pair(bar, window));
		if (GetBarCount() == 1)
			ActivateBar(0);
	}
	catch (...)
	{
		RemoveBar(index);
		throw;
	}
}

VA(0x0042beb0, 0x12)
void t_adv_object_palette_group_window::on_palette_moved(t_adv_object_palette_group& group, int old_index,
                                                         int new_index)
{
	on_palette_inserted(group, new_index);
}

VA(0x0042bed0, 0x11c)
void t_adv_object_palette_group_window::on_removing_palette(t_adv_object_palette_group& group, int index)
{
	SECBar* bar = GetBarPtr(index);

	RemoveBar(index);
	m_windows.erase(bar);
}

VA(0x0042bff0, 0x2f)
BOOL t_adv_object_palette_group_window::OnChangeBar(int index)
{
	AfxGetApp()->WriteProfileInt(k_registry_section, k_registry_entry, index);
	return SECShortcutBar::OnChangeBar(index);
}

VA(0x0042c020, 0x29f)
void t_adv_object_palette_group_window::insert_palettes()
{
	int count = m_group.get_palette_count();

	for (int i = 0; i < count; i++)
	{
		t_adv_object_palette&                     palette = m_group.get_palette(i);
		t_shared_ptr<t_adv_object_palette_window> window(new t_adv_object_palette_window(this, palette));

		window->ModifyStyleEx(WS_EX_CLIENTEDGE, 0);

		SECBar* bar = AddBar(window.get(), palette.get_name().c_str());

		if (bar == NULL)
			throw t_constructor_failure<t_adv_object_palette_group_window>("");
		try
		{
			bar->SetFont(&m_font);
			m_windows.insert(std::make_pair(bar, window));
		}
		catch (...)
		{
			RemoveBar(i);
			throw;
		}
	}
	if (GetBarCount() > 0)
		ActivateBar(0);
}
