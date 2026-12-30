#include "stdafx.h"

#include "edit_adv_object_palette_dialog.h"

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <afxole.h>

#include "adv_actor_model_definition.h"
#include "adv_object_model.h"
#include "adv_object_model_cache.h"
#include "adv_object_palette.h"
#include "adv_object_palette_window.h"
#include "create_default_army.h"
#include "editor_adv_object.h"
#include "editor_adv_object_io.h"
#include "editor_adv_object_type_factory.h"
#include "editor_army.h"
#include "editor_stationary_adv_object.h"
#include "mfc_control_item_insert_failure.h"
#include "mfc_file_buffer.h"
#include "resource.h"
#include "resource_directory.h"
#include "string_insensitive_compare.h"
#include "strip_resource_name.h"

namespace
{

// The dragged model: an object of it, without more of the place that it comes from.
class t_adv_object_data_source : public COleDataSource
{
public:
	t_adv_object_data_source(std::auto_ptr<t_editor_adv_object> object);

protected:
	virtual BOOL OnRenderFileData(LPFORMATETC lpFormatEtc, CFile* pFile);

private:
	t_owned_ptr<t_editor_adv_object> m_object;
}; // SIZE(t_adv_object_data_source, 0x34)

// A model of the list.
struct t_model_entry
{
	t_model_entry(std::string const& name, int index)
		: m_name(name), m_resource_index(index)
	{
	}

	std::string m_name;
	int         m_resource_index;
}; // SIZE(t_model_entry, 0x14)

struct t_model_entry_less
{
	bool operator()(t_model_entry const& left, t_model_entry const& right) const
	{
		return string_insensitive_compare(left.m_name, right.m_name) < 0;
	}
};

VA(0x004e7800, 0x82)
t_adv_object_data_source::t_adv_object_data_source(std::auto_ptr<t_editor_adv_object> object)
	: m_object(object)
{
	DelayRenderFileData(t_adv_object_listing_window_base::get_clipboard_format());
}

VA(0x004e7910, 0x7f)
BOOL t_adv_object_data_source::OnRenderFileData(LPFORMATETC lpFormatEtc, CFile* pFile)
{
	t_mfc_file_buffer buffer(*pFile);

	return write_editor_adv_object(buffer, *m_object) && buffer.pubsync() != -1;
}

// A new object that looks like the model.
VA(0x004e7990, 0x2ce)
std::auto_ptr<t_editor_adv_object> create_adv_object(int resource_index)
{
	std::string name = get_resource(resource_index)->m_name;
	std::string prefix;

	get_prefix(name).swap(prefix);
	strip_type_and_extension(name).swap(name);

	std::auto_ptr<t_editor_adv_object> object;

	if (string_insensitive_compare(prefix, t_resource_traits<t_adv_actor_model_definition>::prefix) == 0)
		object = std::auto_ptr<t_editor_adv_object>(create_default_army(name).release());
	else
	{
		t_resource_cache<t_adv_object_model> model_cache = get_adv_object_model_cache(name);
		t_cached_ptr<t_adv_object_model>     model = model_cache.get();

		object = std::auto_ptr<t_editor_adv_object>(
			create_editor_adv_object(model->get_qualified_type(), model_cache).release());
	}
	return object;
}

}

BEGIN_MESSAGE_MAP(t_edit_adv_object_palette_dialog, CDialog)
	ON_BN_CLICKED(IDCLOSE, on_close_button_clicked)
	ON_NOTIFY(LVN_BEGINDRAG, IDC_ADV_OBJECT_MODELS, on_begin_drag)
	ON_WM_SIZE()
	ON_WM_DESTROY()
	ON_NOTIFY(NM_DBLCLK, IDC_ADV_OBJECT_MODELS, on_model_double_clicked)
END_MESSAGE_MAP()

VA(0x004e7c70, 0x153)
t_edit_adv_object_palette_dialog::t_edit_adv_object_palette_dialog(CWnd* parent, t_adv_object_palette& palette)
	: m_palette(palette), m_is_initialized(false), m_size(0, 0)
{
	create_dialog_template(IDD_EDIT_OBJECT_PALETTE, "edit_object_palette", m_dialog_template);
	InitModalIndirect(m_dialog_template.get(), parent);
}

VA(0x004e7e10, 0x87)
t_edit_adv_object_palette_dialog::~t_edit_adv_object_palette_dialog()
{
}

VA(0x004e7ea0, 0x2b)
void t_edit_adv_object_palette_dialog::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDCLOSE, m_close_button);
	DDX_Control(pDX, IDC_ADV_OBJECT_MODELS, m_model_list);
}

VA(0x004e7ed0, 0x5b0)
BOOL t_edit_adv_object_palette_dialog::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_window.reset(new t_adv_object_palette_window(this, m_palette));
	m_window->ModifyStyle(0, WS_TABSTOP);
	replace_dlg_item(*this, IDC_PALETTE_PANE, *m_window);
	m_window->ShowWindow(SW_SHOW);

	std::string                actor_prefix = t_resource_traits<t_adv_actor_model_definition>::prefix;
	std::string                object_prefix = t_resource_traits<t_adv_object_model_24>::prefix;
	std::vector<t_model_entry> models;
	int                        count = get_resource_count();

	for (int i = 0; i < count; i++)
	{
		std::string name = get_resource(i)->m_name;
		std::string prefix;

		get_prefix(name).swap(prefix);
		if (string_insensitive_compare(prefix, actor_prefix) == 0
		    || string_insensitive_compare(prefix, object_prefix) == 0)
		{
			strip_type_and_extension(name).swap(name);
			models.push_back(t_model_entry(std::string(), i));
			models.back().m_name.swap(name);
		}
	}
	std::sort(models.begin(), models.end(), t_model_entry_less());

	std::vector<t_model_entry>::iterator end = models.end();

	for (std::vector<t_model_entry>::iterator model = models.begin(); model != end; ++model)
	{
		int item = m_model_list.InsertItem(m_model_list.GetItemCount(), model->m_name.c_str());

		if (item == -1)
			throw std::runtime_error("");
		m_model_list.SetItemData(item, model->m_resource_index);
	}

	CRect rect;

	m_model_list.GetClientRect(&rect);
	m_model_list.InsertColumn(0, "", LVCFMT_LEFT, rect.Width(), 0);
	GetWindowRect(&rect);
	m_size = rect.Size();
	m_is_initialized = true;
	return TRUE;
}

VA(0x004e8480, 0x8)
void t_edit_adv_object_palette_dialog::on_close_button_clicked()
{
	EndDialog(IDCLOSE);
}

VA(0x004e8490, 0xf0)
void t_edit_adv_object_palette_dialog::on_begin_drag(NMHDR* pNMHDR, LRESULT* pResult)
{
	std::auto_ptr<t_editor_adv_object> object = create_adv_object(
		m_model_list.GetItemData(reinterpret_cast<NM_LISTVIEW*>(pNMHDR)->iItem));

	if (object.get() != NULL)
	{
		t_adv_object_data_source source(object);

		source.DoDragDrop(DROPEFFECT_COPY);
	}
	*pResult = 0;
}

// Retail bug: DeferWindowPos may move its structure and returns the handle to use from then
// on, which is ignored here.
VA(0x004e8580, 0x1fd)
void t_edit_adv_object_palette_dialog::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	if (m_is_initialized)
	{
		int  x_offset = cx - m_size.cx;
		int  y_offset = cy - m_size.cy;
		HDWP positions = BeginDeferWindowPos(3);

		if (positions == NULL)
			throw std::runtime_error("");
		try
		{
			CRect rect;

			m_model_list.GetWindowRect(&rect);
			ScreenToClient(&rect);
			rect.bottom += y_offset;
			DeferWindowPos(positions, m_model_list.m_hWnd, NULL, rect.left, rect.top, rect.Width(), rect.Height(),
			               SWP_NOZORDER);
			m_window->GetWindowRect(&rect);
			ScreenToClient(&rect);
			rect.right += x_offset;
			rect.bottom += y_offset;
			DeferWindowPos(positions, m_window->m_hWnd, NULL, rect.left, rect.top, rect.Width(), rect.Height(),
			               SWP_NOZORDER);
			m_close_button.GetWindowRect(&rect);
			ScreenToClient(&rect);
			rect.OffsetRect(x_offset, y_offset);
			DeferWindowPos(positions, m_close_button.m_hWnd, NULL, rect.left, rect.top, rect.Width(), rect.Height(),
			               SWP_NOZORDER);
			EndDeferWindowPos(positions);
		}
		catch (...)
		{
			EndDeferWindowPos(positions);
			throw;
		}
	}
	m_size = CSize(cx, cy);
}

VA(0x004e8780, 0xc)
void t_edit_adv_object_palette_dialog::OnDestroy()
{
	m_is_initialized = false;
	CDialog::OnDestroy();
}

VA(0x004e8790, 0x112)
void t_edit_adv_object_palette_dialog::on_model_double_clicked(NMHDR* pNMHDR, LRESULT* pResult)
{
	int item = reinterpret_cast<NM_LISTVIEW*>(pNMHDR)->iItem;

	if (item >= 0)
	{
		std::auto_ptr<t_editor_adv_object> object = create_adv_object(m_model_list.GetItemData(item));

		if (object.get() != NULL)
		{
			int index = m_palette.get_object_count();

			m_palette.add(object);
			m_window->select_object(index);
		}
	}
	*pResult = 0;
}
