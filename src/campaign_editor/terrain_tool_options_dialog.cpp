#include "stdafx.h"

#include "terrain_tool_options_dialog.h"

#include <stdexcept>

#include "campaign_editor_strings.h"
#include "constructor_failure.h"
#include "dialog_template_data.h"
#include "enum_operators.h"
#include "full_terrain_type.h"
#include "resource.h"
// Evidence: the original has a copy of k_pi here and none of k_tile_size, which map_window.h
// brings. Another header may have brought it.
#include "screen_point.h"

namespace
{

inline DWORD get_item_data(t_full_terrain_type type)
{
	return MAKELONG(type.get_type(), type.get_subtype());
}

inline DWORD get_item_data(t_road_type type)
{
	return type;
}

inline DWORD get_item_data(t_rock_terrain_type type)
{
	return type;
}

inline void read_item_data(DWORD data, t_full_terrain_type& type)
{
	type = t_full_terrain_type(static_cast<t_terrain_type>(LOWORD(data)), HIWORD(data));
}

inline void read_item_data(DWORD data, t_road_type& type)
{
	type = static_cast<t_road_type>(data);
}

inline void read_item_data(DWORD data, t_rock_terrain_type& type)
{
	type = static_cast<t_rock_terrain_type>(data);
}

// Adds a kind to the box and returns the index of its line.
template <class t_type>
int add_type(CComboBox& box, char const* name, t_type type, char const* error_message)
{
	DWORD data = get_item_data(type);
	int   index = box.AddString(name);

	if (index == CB_ERR || index == CB_ERRSPACE)
		throw std::runtime_error(error_message);
	box.SetItemData(index, data);
	return index;
}

// What the three dialogs have in common whatever they offer: the brush and the template.
class t_impl_base_base
{
public:
	t_impl_base_base(int brush_size);

	void do_data_exchange(CDataExchange* exchange);
	void on_brush_size_clicked();
	void on_destroy();
	void set_brush_size(int size);

	t_dialog_template m_dialog_template;

protected:
	virtual void on_brush_size_changed() = 0;
	virtual void update_data(bool save) = 0;

	int               m_brush_size; // the number of the button
	bool              m_initialized;
	CComboBox         m_type_box;
}; // SIZE(t_impl_base_base, 0x4c)

VA(0x0063ff60, 0x5c)
t_impl_base_base::t_impl_base_base(int brush_size)
	: m_brush_size(brush_size), m_initialized(false)
{
}

inline void t_impl_base_base::do_data_exchange(CDataExchange* exchange)
{
	DDX_Control(exchange, IDC_TERRAIN_TYPE, m_type_box);
	DDX_Radio(exchange, IDC_SMALL_BRUSH, m_brush_size);
}

inline void t_impl_base_base::on_brush_size_clicked()
{
	int old_size = m_brush_size;

	update_data(true);
	if (m_brush_size != old_size)
		on_brush_size_changed();
}

inline void t_impl_base_base::on_destroy()
{
	m_initialized = false;
}

inline void t_impl_base_base::set_brush_size(int size)
{
	if (size == m_brush_size)
		return;
	m_brush_size = size;
	if (m_initialized)
		update_data(false);
}

// The box with the kinds of ground. The data of a line is the kind that it stands for.
template <class t_type>
class t_impl_base : public t_impl_base_base
{
public:
	t_impl_base(t_type type, int brush_size);

	void on_init_dialog();
	void on_type_selected();
	void set_type(t_type type);

protected:
	virtual void on_type_changed() = 0;
	virtual void fill_type_box() = 0;

	t_type get_type(int index) const;
	void   select_type();

	t_type m_type;
};

template <class t_type>
inline t_impl_base<t_type>::t_impl_base(t_type type, int brush_size)
	: t_impl_base_base(brush_size), m_type(type)
{
}

template <class t_type>
inline t_type t_impl_base<t_type>::get_type(int index) const
{
	t_type type;

	read_item_data(m_type_box.GetItemData(index), type);
	return type;
}

template <class t_type>
inline void t_impl_base<t_type>::on_init_dialog()
{
	fill_type_box();
	select_type();
	m_initialized = true;
}

template <class t_type>
inline void t_impl_base<t_type>::on_type_selected()
{
	t_type type = get_type(m_type_box.GetCurSel());

	if (type == m_type)
		return;
	m_type = type;
	on_type_changed();
}

template <class t_type>
inline void t_impl_base<t_type>::select_type()
{
	int i;

	for (i = 0; true; i++)
	{
		t_type type = get_type(i);

		if (type == m_type)
			break;
	}
	m_type_box.SetCurSel(i);
}

template <class t_type>
inline void t_impl_base<t_type>::set_type(t_type type)
{
	if (type == m_type)
		return;
	m_type = type;
	if (m_initialized)
		select_type();
}

} // namespace

void t_terrain_tool_options_dialog_client::on_brush_size_changed(t_terrain_tool_options_dialog& dialog,
                                                                 int size)
{
}

void t_terrain_tool_options_dialog_client::on_terrain_type_changed(t_terrain_tool_options_dialog& dialog,
                                                                   t_terrain_type type, int subtype)
{
}

class t_terrain_tool_options_dialog::t_impl : public t_impl_base<t_full_terrain_type>
{
public:
	t_impl(t_terrain_tool_options_dialog_client& client, t_terrain_tool_options_dialog& dialog,
	       t_full_terrain_type type, int brush_size);

protected:
	virtual void on_brush_size_changed();
	virtual void update_data(bool save);
	virtual void on_type_changed();
	virtual void fill_type_box();

private:
	t_terrain_tool_options_dialog&        m_dialog;
	t_terrain_tool_options_dialog_client& m_client;
}; // SIZE(t_terrain_tool_options_dialog::t_impl, 0x5c)

inline t_terrain_tool_options_dialog::t_impl::t_impl(
	t_terrain_tool_options_dialog_client& client, t_terrain_tool_options_dialog& dialog, t_full_terrain_type type,
	int brush_size)
	: t_impl_base<t_full_terrain_type>(type, brush_size), m_dialog(dialog), m_client(client)
{
}

VA(0x0063ffc0, 0x15)
void t_terrain_tool_options_dialog::t_impl::on_brush_size_changed()
{
	m_client.on_brush_size_changed(m_dialog, m_brush_size);
}

VA(0x0063ffe0, 0x18)
void t_terrain_tool_options_dialog::t_impl::on_type_changed()
{
	m_client.on_terrain_type_changed(m_dialog, m_type.get_type(), m_type.get_subtype());
}

VA(0x00640000, 0x6a)
void t_terrain_tool_options_dialog::t_impl::fill_type_box()
{
	for (t_terrain_type terrain = k_terrain_water; terrain < k_terrain_count; enum_incr(terrain))
	{
		int subtype_count = get_terrain_subtype_count(terrain);

		for (int subtype = 0; subtype < subtype_count; subtype++)
			add_type(m_type_box, get_terrain_type_name(terrain, subtype).c_str(),
			         t_full_terrain_type(terrain, subtype), "");
	}
}

VA(0x00640070, 0x15)
void t_terrain_tool_options_dialog::t_impl::update_data(bool save)
{
	m_dialog.UpdateData(save);
}

BEGIN_MESSAGE_MAP(t_terrain_tool_options_dialog, CDialog)
	ON_BN_CLICKED(IDC_SMALL_BRUSH, on_brush_size_clicked)
	ON_CBN_SELCHANGE(IDC_TERRAIN_TYPE, on_type_selected)
	ON_BN_CLICKED(IDC_MEDIUM_BRUSH, on_brush_size_clicked)
	ON_BN_CLICKED(IDC_LARGE_BRUSH, on_brush_size_clicked)
	ON_BN_CLICKED(IDC_EXTRA_LARGE_BRUSH, on_brush_size_clicked)
	ON_WM_DESTROY()
END_MESSAGE_MAP()

VA(0x006400a0, 0x1ee)
t_terrain_tool_options_dialog::t_terrain_tool_options_dialog(
	CWnd* parent, t_terrain_tool_options_dialog_client& client, t_terrain_type type, int subtype,
	int brush_size)
	: m_impl(new t_impl(client, *this, t_full_terrain_type(type, subtype), brush_size))
{
	create_dialog_template(IDD_TERRAIN_TOOL, "terrain_tool", m_impl->m_dialog_template);
	if (!CreateIndirect(m_impl->m_dialog_template.get(), parent))
		throw t_constructor_failure<t_terrain_tool_options_dialog>();
}

VA(0x00640490, 0x35)
CSize t_terrain_tool_options_dialog::get_size() const
{
	CRect rect;

	GetWindowRect(&rect);
	return rect.Size();
}

void t_terrain_tool_options_dialog::set_brush_size(int size)
{
	m_impl->set_brush_size(size);
}

VA(0x006404d0, 0x69)
void t_terrain_tool_options_dialog::set_terrain_type(t_terrain_type type, int subtype)
{
	m_impl->set_type(t_full_terrain_type(type, subtype));
}

void t_terrain_tool_options_dialog::DoDataExchange(CDataExchange* pDX)
{
	m_impl->do_data_exchange(pDX);
}

VA(0x00640540, 0x5e)
BOOL t_terrain_tool_options_dialog::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_impl->on_init_dialog();
	return TRUE;
}

VA(0x006405a0, 0x1f)
void t_terrain_tool_options_dialog::on_brush_size_clicked()
{
	m_impl->on_brush_size_clicked();
}

VA(0x006405c0, 0x4f)
void t_terrain_tool_options_dialog::on_type_selected()
{
	m_impl->on_type_selected();
}

void t_terrain_tool_options_dialog::OnOK()
{
}

void t_terrain_tool_options_dialog::OnCancel()
{
}

void t_terrain_tool_options_dialog::OnDestroy()
{
	m_impl->on_destroy();
	CDialog::OnDestroy();
}

// The text of the exception when the box takes no more lines. It is empty.
//
// Chosen for the match, not proven: the names of the two arrays, this one and k_rock_message.
//
// Evidence: the two calls in 0x640650 use 0x74b0e8. Those in 0x640b60 use
// 0x74b1a0. Both point to zero bytes just before the respective MFC message
// maps. Terrain at 0x640000 uses the common empty string at 0x81e44c.
static char const k_road_message[] = "";

void t_road_tool_options_dialog_client::on_brush_size_changed(t_road_tool_options_dialog& dialog, int size)
{
}

void t_road_tool_options_dialog_client::on_road_type_changed(t_road_tool_options_dialog& dialog,
                                                             t_road_type type)
{
}

class t_road_tool_options_dialog::t_impl : public t_impl_base<t_road_type>
{
public:
	t_impl(t_road_tool_options_dialog_client& client, t_road_tool_options_dialog& dialog,
	       t_road_type type, int brush_size);

protected:
	virtual void on_brush_size_changed();
	virtual void update_data(bool save);
	virtual void on_type_changed();
	virtual void fill_type_box();

private:
	t_road_tool_options_dialog&        m_dialog;
	t_road_tool_options_dialog_client& m_client;
}; // SIZE(t_road_tool_options_dialog::t_impl, 0x58)

inline t_road_tool_options_dialog::t_impl::t_impl(
	t_road_tool_options_dialog_client& client, t_road_tool_options_dialog& dialog, t_road_type type,
	int brush_size)
	: t_impl_base<t_road_type>(type, brush_size), m_dialog(dialog), m_client(client)
{
}

VA(0x00640610, 0x15)
void t_road_tool_options_dialog::t_impl::on_brush_size_changed()
{
	m_client.on_brush_size_changed(m_dialog, m_brush_size);
}

VA(0x00640630, 0x14)
void t_road_tool_options_dialog::t_impl::on_type_changed()
{
	m_client.on_road_type_changed(m_dialog, m_type);
}

VA(0x00640650, 0x67)
void t_road_tool_options_dialog::t_impl::fill_type_box()
{
	add_type(m_type_box, k_road_eraser_str.c_str(), k_road_none, k_road_message);
	for (t_road_type type = k_road_gravel; type < k_road_type_count; enum_incr(type))
		add_type(m_type_box, get_road_type_description(type).c_str(), type, k_road_message);
}

void t_road_tool_options_dialog::t_impl::update_data(bool save)
{
	m_dialog.UpdateData(save);
}

BEGIN_MESSAGE_MAP(t_road_tool_options_dialog, CDialog)
	ON_BN_CLICKED(IDC_SMALL_BRUSH, on_brush_size_clicked)
	ON_CBN_SELCHANGE(IDC_TERRAIN_TYPE, on_type_selected)
	ON_BN_CLICKED(IDC_MEDIUM_BRUSH, on_brush_size_clicked)
	ON_BN_CLICKED(IDC_LARGE_BRUSH, on_brush_size_clicked)
	ON_BN_CLICKED(IDC_EXTRA_LARGE_BRUSH, on_brush_size_clicked)
	ON_WM_DESTROY()
END_MESSAGE_MAP()

VA(0x006406d0, 0x1e7)
t_road_tool_options_dialog::t_road_tool_options_dialog(
	CWnd* parent, t_road_tool_options_dialog_client& client, t_road_type type,
	int brush_size)
	: m_impl(new t_impl(client, *this, type, brush_size))
{
	create_dialog_template(IDD_TERRAIN_TOOL, "terrain_tool", m_impl->m_dialog_template);
	if (!CreateIndirect(m_impl->m_dialog_template.get(), parent))
		throw t_constructor_failure<t_road_tool_options_dialog>();
}

CSize t_road_tool_options_dialog::get_size() const
{
	CRect rect;

	GetWindowRect(&rect);
	return rect.Size();
}

void t_road_tool_options_dialog::set_brush_size(int size)
{
	m_impl->set_brush_size(size);
}

void t_road_tool_options_dialog::set_road_type(t_road_type type)
{
	m_impl->set_type(type);
}

VA(0x00640ac0, 0x2c)
void t_road_tool_options_dialog::DoDataExchange(CDataExchange* pDX)
{
	m_impl->do_data_exchange(pDX);
}

VA(0x00640af0, 0x4c)
BOOL t_road_tool_options_dialog::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_impl->on_init_dialog();
	return TRUE;
}

void t_road_tool_options_dialog::on_brush_size_clicked()
{
	m_impl->on_brush_size_clicked();
}

void t_road_tool_options_dialog::on_type_selected()
{
	m_impl->on_type_selected();
}

void t_road_tool_options_dialog::OnOK()
{
}

void t_road_tool_options_dialog::OnCancel()
{
}

VA(0x00640b40, 0xc)
void t_road_tool_options_dialog::OnDestroy()
{
	m_impl->on_destroy();
	CDialog::OnDestroy();
}

static char const k_rock_message[] = "";

VA(0x00640b50, 0x3)
void t_rock_terrain_tool_options_dialog_client::on_brush_size_changed(t_rock_terrain_tool_options_dialog& dialog,
                                                                      int size)
{
}

void t_rock_terrain_tool_options_dialog_client::on_rock_terrain_type_changed(
	t_rock_terrain_tool_options_dialog& dialog, t_rock_terrain_type type)
{
}

class t_rock_terrain_tool_options_dialog::t_impl : public t_impl_base<t_rock_terrain_type>
{
public:
	t_impl(t_rock_terrain_tool_options_dialog_client& client, t_rock_terrain_tool_options_dialog& dialog,
	       t_rock_terrain_type type, int brush_size);

protected:
	virtual void on_brush_size_changed();
	virtual void update_data(bool save);
	virtual void on_type_changed();
	virtual void fill_type_box();

private:
	t_rock_terrain_tool_options_dialog&        m_dialog;
	t_rock_terrain_tool_options_dialog_client& m_client;
}; // SIZE(t_rock_terrain_tool_options_dialog::t_impl, 0x58)

inline t_rock_terrain_tool_options_dialog::t_impl::t_impl(
	t_rock_terrain_tool_options_dialog_client& client, t_rock_terrain_tool_options_dialog& dialog,
	t_rock_terrain_type type, int brush_size)
	: t_impl_base<t_rock_terrain_type>(type, brush_size), m_dialog(dialog), m_client(client)
{
}

void t_rock_terrain_tool_options_dialog::t_impl::on_brush_size_changed()
{
	m_client.on_brush_size_changed(m_dialog, m_brush_size);
}

void t_rock_terrain_tool_options_dialog::t_impl::on_type_changed()
{
	m_client.on_rock_terrain_type_changed(m_dialog, m_type);
}

VA(0x00640b60, 0x67)
void t_rock_terrain_tool_options_dialog::t_impl::fill_type_box()
{
	add_type(m_type_box, k_rock_terrain_eraser_str.c_str(), k_rock_none, k_rock_message);
	for (t_rock_terrain_type type = k_rock_cave; type < k_rock_terrain_type_count; enum_incr(type))
		add_type(m_type_box, get_rock_terrain_type_description(type).c_str(), type, k_rock_message);
}

VA(0x00640bd0, 0x15)
void t_rock_terrain_tool_options_dialog::t_impl::update_data(bool save)
{
	m_dialog.UpdateData(save);
}

BEGIN_MESSAGE_MAP(t_rock_terrain_tool_options_dialog, CDialog)
	ON_BN_CLICKED(IDC_SMALL_BRUSH, on_brush_size_clicked)
	ON_CBN_SELCHANGE(IDC_TERRAIN_TYPE, on_type_selected)
	ON_BN_CLICKED(IDC_MEDIUM_BRUSH, on_brush_size_clicked)
	ON_BN_CLICKED(IDC_LARGE_BRUSH, on_brush_size_clicked)
	ON_BN_CLICKED(IDC_EXTRA_LARGE_BRUSH, on_brush_size_clicked)
	ON_WM_DESTROY()
END_MESSAGE_MAP()

VA(0x00640c00, 0x1e7)
t_rock_terrain_tool_options_dialog::t_rock_terrain_tool_options_dialog(
	CWnd* parent, t_rock_terrain_tool_options_dialog_client& client, t_rock_terrain_type type,
	int brush_size)
	: m_impl(new t_impl(client, *this, type, brush_size))
{
	create_dialog_template(IDD_TERRAIN_TOOL, "terrain_tool", m_impl->m_dialog_template);
	if (!CreateIndirect(m_impl->m_dialog_template.get(), parent))
		throw t_constructor_failure<t_rock_terrain_tool_options_dialog>();
}

CSize t_rock_terrain_tool_options_dialog::get_size() const
{
	CRect rect;

	GetWindowRect(&rect);
	return rect.Size();
}

VA(0x00640ff0, 0x20)
void t_rock_terrain_tool_options_dialog::set_brush_size(int size)
{
	m_impl->set_brush_size(size);
}

VA(0x00641010, 0x4b)
void t_rock_terrain_tool_options_dialog::set_rock_terrain_type(t_rock_terrain_type type)
{
	m_impl->set_type(type);
}

void t_rock_terrain_tool_options_dialog::DoDataExchange(CDataExchange* pDX)
{
	m_impl->do_data_exchange(pDX);
}

BOOL t_rock_terrain_tool_options_dialog::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_impl->on_init_dialog();
	return TRUE;
}

void t_rock_terrain_tool_options_dialog::on_brush_size_clicked()
{
	m_impl->on_brush_size_clicked();
}

VA(0x00641060, 0x3a)
void t_rock_terrain_tool_options_dialog::on_type_selected()
{
	m_impl->on_type_selected();
}

void t_rock_terrain_tool_options_dialog::OnOK()
{
}

void t_rock_terrain_tool_options_dialog::OnCancel()
{
}

void t_rock_terrain_tool_options_dialog::OnDestroy()
{
	m_impl->on_destroy();
	CDialog::OnDestroy();
}
