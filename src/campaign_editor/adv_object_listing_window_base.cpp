#include "stdafx.h"

#include "adv_object_listing_window_base.h"

#include <afxole.h>
#include <string.h>

#include <stdexcept>
#include <vector>

#include "adv_object_menu.h"
#include "constructor_failure.h"
#include "create_object_thumbnail.h"
#include "edit_adv_object.h"
#include "edit_adv_object_context.h"
#include "editor_adv_object.h"
#include "editor_adv_object_io.h"
#include "editor_clipboard.h"
#include "editor_script_action.h"
#include "editor_script_enumeration_client.h"
#include "editor_script_expression.h"
#include "editor_script_variable_enumerator.h"
#include "editor_scriptable_object.h"
#include "mfc_dc_state.h"
#include "mfc_dib_section.h"
#include "mfc_file_buffer.h"
#include "mfc_screen_rect.h"
#include "resource.h"
#include "screen_rect.h"
#include "streambuf_operators.h"

DATA_AT(0x0081e350)
extern t_screen_point const k_palette_thumbnail_size(60, 60);

namespace
{

// While an object is held over the first or the last row, in milliseconds.
int const k_scroll_delay = 333;

DATA_AT(0x0081e440)
UINT s_clipboard_format = 0;

class t_adv_object_data_source : public COleDataSource
{
public:
	t_adv_object_data_source(t_adv_object_listing_window_base::t_impl& window,
	                         std::auto_ptr<t_editor_adv_object>        object);

protected:
	virtual BOOL OnRenderFileData(LPFORMATETC lpFormatEtc, CFile* pFile);

private:
	t_owned_ptr<t_editor_adv_object>          m_object;
	t_adv_object_listing_window_base::t_impl& m_window;
}; // SIZE(t_adv_object_data_source, 0x38)

class t_drop_target : public COleDropTarget
{
public:
	t_drop_target(t_adv_object_listing_window_base::t_impl& window);

protected:
	virtual DROPEFFECT OnDragEnter(CWnd* pWnd, COleDataObject* pDataObject, DWORD dwKeyState, CPoint point);
	virtual void       OnDragLeave(CWnd* pWnd);
	virtual DROPEFFECT OnDragOver(CWnd* pWnd, COleDataObject* pDataObject, DWORD dwKeyState, CPoint point);
	virtual BOOL       OnDrop(CWnd* pWnd, COleDataObject* pDataObject, DROPEFFECT dropEffect, CPoint point);

private:
	t_adv_object_listing_window_base::t_impl& m_window;
}; // SIZE(t_drop_target, 0x38)

// An object in a list is on no map. Its scripts can name only the variables that they use
// themselves.
class t_internal_edit_context : public t_edit_adv_object_context
{
public:
	t_internal_edit_context(t_editor_adv_object const& object);

	virtual void                     add_boolean_variable_name(std::string const& name) const;
	virtual void                     add_numeric_variable_name(std::string const& name) const;
	virtual t_editor_name_set const& get_boolean_variable_names() const;
	virtual t_editor_name_set const& get_campaign_hero_names() const;
	virtual t_editor_name_set const& get_deletion_marker_names() const;
	virtual t_editor_name_set const& get_hero_names() const;
	virtual t_editor_name_set const& get_numeric_variable_names() const;
	virtual t_editor_name_set const& get_placed_event_names() const;
	virtual t_editor_name_set const& get_town_names() const;
	virtual t_town_type              get_town_type() const;
	virtual t_editor_name_set const& get_triggerable_event_names() const;
	virtual bool                     has_players() const;

	void receive_boolean_variable_name(std::string const& name)
	{
		m_boolean_variable_names.insert(name);
	}
	void receive_numeric_variable_name(std::string const& name)
	{
		m_numeric_variable_names.insert(name);
	}

private:
	class t_variable_enumerator;

	t_editor_name_set         m_hero_names;
	t_editor_name_set         m_town_names;
	t_editor_name_set         m_deletion_marker_names;
	t_editor_name_set         m_triggerable_event_names;
	t_editor_name_set         m_placed_event_names;
	mutable t_editor_name_set m_boolean_variable_names;
	mutable t_editor_name_set m_numeric_variable_names;
}; // SIZE(t_internal_edit_context, 0x74)

class t_internal_edit_context::t_variable_enumerator
	: private t_editor_script_variable_enumerator<t_internal_edit_context&>
	, private t_editor_script_action_enumeration_client
	, private t_editor_script_expression_enumeration_client
{
public:
	t_variable_enumerator(t_internal_edit_context& context)
		: t_editor_script_variable_enumerator<t_internal_edit_context&>(context)
	{
	}

	void enumerate(t_editor_adv_object const& object)
	{
		t_editor_scriptable_object const* scriptable_object = dynamic_cast<t_editor_scriptable_object const*>(&object);

		if (scriptable_object != NULL)
		{
			scriptable_object->enumerate_script_actions(*this);
			scriptable_object->enumerate_script_expressions(*this);
		}
	}

	virtual void receive(t_editor_script_action const& action, t_script_context context);
	virtual void receive(t_editor_script_boolean_expression const& expression, t_script_context context);
	virtual void receive(t_editor_script_numeric_expression const& expression, t_script_context context);
}; // SIZE(t_variable_enumerator, 0x18)

std::auto_ptr<t_editor_adv_object> clone_adv_object(t_editor_adv_object const& object);

}

class t_adv_object_listing_window_base::t_impl
{
public:
	t_impl(t_adv_object_listing_window_base& window);
	~t_impl();

	void           clear_drag_object();
	void           clear_tool_tips();
	t_screen_rect  compute_drag_rect() const;
	void           draw(t_screen_rect const& rect);
	void           draw_drag_image(CDC& dc, t_screen_point const& point);
	void           draw_object(int index, CDC& dc, t_screen_point const& pos, bool is_selected);
	void           edit_object(int index);
	void           ensure_visible(int index);
	t_screen_rect  get_client_rect() const;
	DROPEFFECT     get_drop_effect(DWORD key_state) const;
	t_screen_point get_grid_size(int width) const; // the columns and the rows in a window of this width
	t_screen_rect  get_object_rect(int index) const;
	int            hit_test(t_screen_point const& point) const; // -1 beside the pictures
	DROPEFFECT     on_drag_enter(COleDataObject* data_object, DWORD key_state, CPoint point);
	DROPEFFECT     on_drag_over(COleDataObject* data_object, DWORD key_state, CPoint point);
	bool           on_drop(COleDataObject* data_object, DROPEFFECT effect, CPoint point);
	void           on_v_scroll(UINT code, int new_pos);
	void           redraw();
	void           redraw_object(int index);
	void           redraw_selection();
	void           register_tool_tips();
	void           select_object(int index);
	void           update_scroll_bar();
	void           update_tool_tips();

	enum t_scroll_direction
	{
		k_scroll_none,
		k_scroll_up,
		k_scroll_down
	};

	// The frame of a picture, its shadow, and the space around both.
	//
	//   x    0  1  2                 62 63    67 68
	//   y  0 +-------------------------------------+
	//      1 |  +--------------------+             |
	//        |  |                    |             |
	//      5 |  |                    |#####        |
	//        |  |      60 by 60      |#####        |
	//        |  |                    |#####        |
	//     62 |  +--------------------+#####        |
	//     63 |      #######################        |
	//     67 |                                     |
	//     68 +-------------------------------------+
	//
	// The frame is one pixel wide, the shadow (#) four, and it begins four pixels further in than
	// the frame. The next cell begins at 68. The pictures of a brush are 60 by 70, with the weight
	// below.
	//
	// Evidence: the code keeps the copies that operator* makes of them, which VC6 leaves out for
	// constants that only this file knows. That they are members is our guess.
	static t_screen_point const k_frame_size;
	static t_screen_point const k_shadow_size;
	static t_screen_point const k_margin_size;

	t_adv_object_listing_window_base& m_window;
	t_owned_ptr<t_drop_target>        m_drop_target;
	t_owned_ptr<CToolTipCtrl>         m_tool_tips;
	t_screen_point                    m_client_size;
	t_owned_ptr<CBitmap>              m_back_buffer;
	int                               m_selection;
	int                               m_first_tool; // the objects that have a tool tip now
	int                               m_end_tool;
	t_screen_point                    m_drag_point;
	t_owned_ptr<t_editor_adv_object>  m_dragged_object; // null while nothing is dragged over the window
	t_owned_ptr<CBitmap>              m_drag_image;
	bool                              m_is_own_object; // the dragged one
	bool                              m_was_moved;     // the dragged object was dropped here again
	bool                              m_moves_by_default;
	int                               m_move_target;
	t_scroll_direction                m_scroll_direction;
	DWORD                             m_scroll_time;
	t_handler_1<CMenu*>               m_context_menu_handler;
}; // SIZE(t_adv_object_listing_window_base::t_impl, 0x48)

DATA_AT(0x0081e370)
t_screen_point const t_adv_object_listing_window_base::t_impl::k_frame_size(1, 1);
DATA_AT(0x0081e360)
t_screen_point const t_adv_object_listing_window_base::t_impl::k_shadow_size(4, 4);
DATA_AT(0x0081e348)
t_screen_point const t_adv_object_listing_window_base::t_impl::k_margin_size(1, 1);

namespace
{

VA(0x0041b360, 0x8b)
t_adv_object_data_source::t_adv_object_data_source(t_adv_object_listing_window_base::t_impl& window,
                                                   std::auto_ptr<t_editor_adv_object>        object)
	: m_object(object), m_window(window)
{
	DelayRenderFileData(s_clipboard_format);
}

VA(0x0041b470, 0xbc)
BOOL t_adv_object_data_source::OnRenderFileData(LPFORMATETC lpFormatEtc, CFile* pFile)
{
	t_mfc_file_buffer buffer(*pFile);

	if (!write_editor_adv_object(buffer, *m_object))
		return FALSE;
	try
	{
		t_adv_object_listing_window_base::t_impl& impl = m_window;

		impl.m_window.write_drag_data(buffer);
	}
	catch (t_streambuf_write_failure const&)
	{
		return FALSE;
	}
	return buffer.pubsync() != -1;
}

t_drop_target::t_drop_target(t_adv_object_listing_window_base::t_impl& window)
	: m_window(window)
{
	Register(&m_window.m_window);
}

VA(0x0041b540, 0x1f)
DROPEFFECT t_drop_target::OnDragEnter(CWnd* pWnd, COleDataObject* pDataObject, DWORD dwKeyState, CPoint point)
{
	return m_window.on_drag_enter(pDataObject, dwKeyState, point);
}

VA(0x0041b560, 0x151)
void t_drop_target::OnDragLeave(CWnd* pWnd)
{
	m_window.clear_drag_object();
}

VA(0x0041b720, 0x1f)
DROPEFFECT t_drop_target::OnDragOver(CWnd* pWnd, COleDataObject* pDataObject, DWORD dwKeyState, CPoint point)
{
	return m_window.on_drag_over(pDataObject, dwKeyState, point);
}

VA(0x0041b740, 0x24)
BOOL t_drop_target::OnDrop(CWnd* pWnd, COleDataObject* pDataObject, DROPEFFECT dropEffect, CPoint point)
{
	return m_window.on_drop(pDataObject, dropEffect, point);
}

VA(0x0041b770, 0x12)
void t_internal_edit_context::t_variable_enumerator::receive(t_editor_script_action const& action, t_script_context context)
{
	t_editor_script_variable_enumerator<t_internal_edit_context&>::enumerate(action);
}

VA(0x0041b790, 0x26)
void t_internal_edit_context::t_variable_enumerator::receive(t_editor_script_boolean_expression const& expression,
                                                             t_script_context                          context)
{
	t_editor_script_variable_enumerator<t_internal_edit_context&>::enumerate(expression);
}

VA(0x0041b7c0, 0x26)
void t_internal_edit_context::t_variable_enumerator::receive(t_editor_script_numeric_expression const& expression,
                                                             t_script_context                          context)
{
	t_editor_script_variable_enumerator<t_internal_edit_context&>::enumerate(expression);
}

VA(0x0041b7f0, 0x187)
t_internal_edit_context::t_internal_edit_context(t_editor_adv_object const& object)
{
	t_variable_enumerator enumerator(*this);

	enumerator.enumerate(object);
}

VA(0x0041be50, 0x1b)
void t_internal_edit_context::add_boolean_variable_name(std::string const& name) const
{
	m_boolean_variable_names.insert(name);
}

VA(0x0041be70, 0x1b)
void t_internal_edit_context::add_numeric_variable_name(std::string const& name) const
{
	m_numeric_variable_names.insert(name);
}

VA(0x0041be90, 0x4)
t_editor_name_set const& t_internal_edit_context::get_boolean_variable_names() const
{
	return m_boolean_variable_names;
}

VA(0x0041bea0, 0x4)
t_editor_name_set const& t_internal_edit_context::get_campaign_hero_names() const
{
	return m_hero_names;
}

VA(0x0041beb0, 0x4)
t_editor_name_set const& t_internal_edit_context::get_deletion_marker_names() const
{
	return m_deletion_marker_names;
}

t_editor_name_set const& t_internal_edit_context::get_hero_names() const
{
	return m_hero_names;
}

VA(0x0041bec0, 0x4)
t_editor_name_set const& t_internal_edit_context::get_numeric_variable_names() const
{
	return m_numeric_variable_names;
}

VA(0x0041bed0, 0x4)
t_editor_name_set const& t_internal_edit_context::get_placed_event_names() const
{
	return m_placed_event_names;
}

VA(0x0041bee0, 0x4)
t_editor_name_set const& t_internal_edit_context::get_town_names() const
{
	return m_town_names;
}

VA(0x0041bef0, 0x4)
t_town_type t_internal_edit_context::get_town_type() const
{
	return k_town_none;
}

VA(0x0041bf00, 0x4)
t_editor_name_set const& t_internal_edit_context::get_triggerable_event_names() const
{
	return m_triggerable_event_names;
}

bool t_internal_edit_context::has_players() const
{
	return false;
}

VA(0x0041bf10, 0xa2)
std::auto_ptr<t_editor_adv_object> clone_adv_object(t_editor_adv_object const& object)
{
	std::auto_ptr<t_abstract_adv_object> copy = object.clone();
	std::auto_ptr<t_editor_adv_object>   result(dynamic_cast<t_editor_adv_object*>(copy.release()));

	return result;
}

}

VA(0x0041bfc0, 0x42)
t_adv_object_listing_window_base::t_impl::t_impl(t_adv_object_listing_window_base& window)
	: m_window(window), m_selection(k_no_selection), m_first_tool(0), m_end_tool(0), m_is_own_object(false), m_was_moved(false),
	  m_moves_by_default(true)
{
}

VA(0x0041c010, 0xb8)
t_adv_object_listing_window_base::t_impl::~t_impl()
{
}

void t_adv_object_listing_window_base::t_impl::clear_drag_object()
{
	if (m_dragged_object.get() == NULL)
		return;

	CRect rect(compute_drag_rect());

	m_dragged_object.reset();
	m_drag_image.reset();
	m_window.InvalidateRect(&rect, FALSE);
	m_window.UpdateWindow();
}

void t_adv_object_listing_window_base::t_impl::clear_tool_tips()
{
	for (int i = m_first_tool; i < m_end_tool; i++)
		m_tool_tips->DelTool(&m_window, i + 1);
	m_end_tool = 0;
	m_first_tool = 0;
}

// The part of the dragged picture that is inside of the window.
//
// Evidence: the order in which LINK met the imports. GetClientRect stands behind the names of
// OnDragLeave and in front of those of draw, CToolTipCtrl's object in front of CGdiObject's, so
// ordinary functions that name them stand between the two, and LINK dropped them. The names of
// these and of the other helpers without an address are ours.
t_screen_rect t_adv_object_listing_window_base::t_impl::compute_drag_rect() const
{
	t_screen_rect rect(-(m_window.get_image_size() / 2 + k_frame_size), m_window.get_image_size() + k_frame_size * 2);

	rect += m_drag_point;
	return intersection(rect, get_client_rect());
}

// Evidence: there is one exit, so no return stands in the inner loop: VC6 would write the end of
// the selection twice. It follows the flag at once, and no test of it is left.
//
// The screen DC is gone before the bitmap is selected, here and in the two other places. It is no
// temporary in the call: VC6 would test the address of that one.
VA(0x0041c0d0, 0x36d)
void t_adv_object_listing_window_base::t_impl::draw(t_screen_rect const& rect)
{
	t_screen_rect  client_rect = get_client_rect();
	t_screen_point grid_size = get_grid_size(client_rect.width());
	int            scroll_pos = m_window.GetScrollPos(SB_VERT);
	t_screen_point cell_size = m_window.get_cell_size();
	CDC            dc;

	{
		CClientDC client_dc(NULL);

		dc.CreateCompatibleDC(&client_dc);
	}

	t_dc_selection<CBitmap> bitmap_selection(dc, m_back_buffer.get());

	dc.IntersectClipRect(rect.left, rect.top, rect.right, rect.bottom);
	{
		CBrush                 brush(GetSysColor(COLOR_3DFACE));
		t_dc_selection<CBrush> brush_selection(dc, &brush);

		dc.PatBlt(rect.left, rect.top, rect.width(), rect.height(), PATCOPY);
	}

	int first_row = rect.top / cell_size.y + scroll_pos;
	int end_row = (rect.bottom + cell_size.y - 1) / cell_size.y + scroll_pos;

	if (end_row > grid_size.y)
		end_row = grid_size.y;

	int first_column = rect.left / cell_size.x;
	int end_column = (rect.right + cell_size.x - 1) / cell_size.x;

	if (end_column > grid_size.x)
		end_column = grid_size.x;

	int  num_objects = m_window.get_num_objects();
	bool is_past_last = false;

	for (int row = first_row; row < end_row; row++)
	{
		for (int column = first_column; column < end_column; column++)
		{
			int index = row * grid_size.x + column;

			if (index >= num_objects)
			{
				is_past_last = true;
				break;
			}

			t_screen_point pos(column * cell_size.x, (row - scroll_pos) * cell_size.y);

			draw_object(index, dc, pos, index == m_selection);
		}
		if (is_past_last)
			break;
	}
}

VA(0x0041c500, 0x27f)
void t_adv_object_listing_window_base::t_impl::draw_drag_image(CDC& dc, t_screen_point const& point)
{
	t_screen_rect rect(-(m_window.get_image_size() / 2 + k_frame_size), m_window.get_image_size() + k_frame_size * 2);

	rect += point;
	{
		CBrush brush;

		brush.CreateStockObject(NULL_BRUSH);

		t_dc_selection<CBrush> brush_selection(dc, &brush);
		CPen                   pen(PS_SOLID, 1, GetSysColor(COLOR_WINDOWFRAME));
		t_dc_selection<CPen>   pen_selection(dc, &pen);

		dc.Rectangle(rect.left, rect.top, rect.right, rect.bottom);
	}

	CDC image_dc;

	image_dc.CreateCompatibleDC(&dc);

	t_dc_selection<CBitmap> image_selection(image_dc, m_drag_image.get());

	dc.BitBlt(rect.left + k_frame_size.x, rect.top + k_frame_size.y, m_window.get_image_size().x,
	          m_window.get_image_size().y, &image_dc, 0, 0, SRCCOPY);
}

VA(0x0041c810, 0x60e)
void t_adv_object_listing_window_base::t_impl::draw_object(int index, CDC& dc, t_screen_point const& pos, bool is_selected)
{
	bool has_focus = CWnd::GetFocus() == &m_window;

	{
		CBrush                 brush(GetSysColor(COLOR_3DSHADOW));
		t_dc_selection<CBrush> brush_selection(dc, &brush);
		t_screen_rect          rect;

		rect.left = k_margin_size.x + m_window.get_image_size().x + k_frame_size.x * 2;
		rect.right = rect.left + k_shadow_size.x;
		rect.top = k_margin_size.y + k_shadow_size.y;
		rect.bottom = rect.top + m_window.get_image_size().y + k_frame_size.y * 2 - k_shadow_size.y;
		rect += pos;
		dc.PatBlt(rect.left, rect.top, rect.width(), rect.height(), PATCOPY);

		rect.left = k_margin_size.x + k_shadow_size.x;
		rect.right = rect.left + m_window.get_image_size().x + k_frame_size.x * 2;
		rect.top = k_margin_size.y + m_window.get_image_size().y + k_frame_size.y * 2;
		rect.bottom = rect.top + k_shadow_size.y;
		rect += pos;
		dc.PatBlt(rect.left, rect.top, rect.width(), rect.height(), PATCOPY);
	}
	{
		CBrush brush;

		brush.CreateStockObject(NULL_BRUSH);

		t_dc_selection<CBrush> brush_selection(dc, &brush);
		CPen                   pen(PS_SOLID, 1, GetSysColor(COLOR_WINDOWFRAME));
		t_dc_selection<CPen>   pen_selection(dc, &pen);
		t_screen_rect          rect;

		rect.left = k_margin_size.x;
		rect.right = rect.left + m_window.get_image_size().x + k_frame_size.x * 2;
		rect.top = k_margin_size.y;
		rect.bottom = rect.top + m_window.get_image_size().y + k_frame_size.y * 2;
		rect += pos;
		dc.Rectangle(rect.left, rect.top, rect.right, rect.bottom);
	}

	t_abstract_bitmap<unsigned short> const& thumbnail = m_window.get_thumbnail(index, has_focus && is_selected);
	t_mfc_dib_section<unsigned short>        image(thumbnail.get_width(), thumbnail.get_height());

	thumbnail.draw_to(image);

	CDC image_dc;

	image_dc.CreateCompatibleDC(&dc);

	t_dc_selection<CBitmap> image_selection(image_dc, &image);
	t_screen_point          image_pos = pos + k_margin_size + k_frame_size;

	dc.BitBlt(image_pos.x, image_pos.y, m_window.get_image_size().x, m_window.get_image_size().y, &image_dc, 0, 0, SRCCOPY);
	if (is_selected)
	{
		CRect rect;

		rect.left = k_margin_size.x + k_frame_size.x + 1;
		rect.right = rect.left + m_window.get_image_size().x - 2;
		rect.top = k_margin_size.y + k_frame_size.y + 1;
		rect.bottom = rect.top + m_window.get_image_size().y - 2;
		rect.OffsetRect(pos.x, pos.y);
		dc.DrawFocusRect(rect);
	}
}

VA(0x0041d2c0, 0x15c)
void t_adv_object_listing_window_base::t_impl::edit_object(int index)
{
	std::auto_ptr<t_editor_adv_object> object = clone_adv_object(m_window.get_adv_object(index));
	t_internal_edit_context            context(*object);

	if (edit_adv_object(&m_window, *object, context))
		m_window.replace_adv_object(index, object);
}

VA(0x0041d640, 0x14d)
void t_adv_object_listing_window_base::t_impl::ensure_visible(int index)
{
	t_screen_rect  client_rect = get_client_rect();
	t_screen_point grid_size = get_grid_size(client_rect.width());
	int            first_row = m_window.GetScrollPos(SB_VERT);
	int            last_row = first_row + client_rect.height() / m_window.get_cell_size().y - 1;

	if (last_row - first_row < 0)
		last_row = first_row;

	int row = index / grid_size.x;

	if (row < first_row)
		on_v_scroll(SB_THUMBPOSITION, row);
	else if (row > last_row)
		on_v_scroll(SB_THUMBPOSITION, row - last_row + first_row);
}

VA(0x0041d790, 0x39)
t_screen_rect t_adv_object_listing_window_base::t_impl::get_client_rect() const
{
	CRect rect;

	m_window.GetClientRect(&rect);
	return to_screen_rect(rect);
}

// What the user would get by dropping the object now.
DROPEFFECT t_adv_object_listing_window_base::t_impl::get_drop_effect(DWORD key_state) const
{
	if (!m_moves_by_default && !m_is_own_object)
		return key_state & MK_SHIFT ? DROPEFFECT_MOVE : DROPEFFECT_COPY;
	return key_state & MK_CONTROL ? DROPEFFECT_COPY : DROPEFFECT_MOVE;
}

// Evidence: draw and register_tool_tips keep both numbers together in the frame, as a point.
VA(0x0041d7d0, 0x8b)
t_screen_point t_adv_object_listing_window_base::t_impl::get_grid_size(int width) const
{
	t_screen_point cell_size = m_window.get_cell_size();
	t_screen_point result;

	result.x = width >= cell_size.x * 2 ? width / cell_size.x : 1;
	result.y = (m_window.get_num_objects() + result.x - 1) / result.x;
	return result;
}

VA(0x0041d860, 0x159)
t_screen_rect t_adv_object_listing_window_base::t_impl::get_object_rect(int index) const
{
	t_screen_point cell_size = m_window.get_cell_size();
	t_screen_rect  client_rect = get_client_rect();
	int            width = client_rect.width();
	t_screen_point grid_size = get_grid_size(width);
	int            row = index / grid_size.x;
	int            column = index % grid_size.x;

	return t_screen_rect(t_screen_point(column * cell_size.x, (row - m_window.GetScrollPos(SB_VERT)) * cell_size.y),
	                     cell_size);
}

VA(0x0041d9c0, 0x21d)
int t_adv_object_listing_window_base::t_impl::hit_test(t_screen_point const& point) const
{
	t_screen_point cell_size = m_window.get_cell_size();
	int            scroll_pos = m_window.GetScrollPos(SB_VERT);
	int            row = point.y / cell_size.y + scroll_pos;
	int            column = point.x / cell_size.x;
	int            num_columns = get_grid_size(get_client_rect().width()).x;

	if (column >= num_columns)
		return k_no_selection;

	int index = row * num_columns + column;

	if (index >= m_window.get_num_objects())
		return k_no_selection;

	t_screen_point rest(point.x - column * cell_size.x, point.y - (row - scroll_pos) * cell_size.y);
	t_screen_rect  rect(k_margin_size, k_frame_size * 2 + m_window.get_image_size());

	if (!is_point_in_rect(rest, rect))
		return k_no_selection;
	return index;
}

VA(0x0041dbe0, 0x410)
DROPEFFECT t_adv_object_listing_window_base::t_impl::on_drag_enter(COleDataObject* data_object, DWORD key_state, CPoint point)
{
	if (!data_object->IsDataAvailable(s_clipboard_format))
		return DROPEFFECT_NONE;

	t_owned_ptr<t_editor_adv_object> object;
	bool                             is_own_object;

	{
		t_owned_ptr<CFile> file(data_object->GetFileData(s_clipboard_format));
		t_mfc_file_buffer  buffer(*file);

		object = read_editor_adv_object(buffer, k_adv_object_source_drag, k_adv_object_version);
		if (object.get() == NULL)
			return DROPEFFECT_NONE;
		is_own_object = m_window.is_own_drag_data(buffer);
	}
	{
		t_owned_ptr<t_mfc_dib_section<unsigned short> > image;

		{
			t_owned_ptr<t_abstract_bitmap<unsigned short> > thumbnail(
				create_object_thumbnail(*object, false, m_window.get_image_size()));

			image.reset(new t_mfc_dib_section<unsigned short>(thumbnail->get_width(), thumbnail->get_height()));
			thumbnail->draw_to(*image);
		}
		m_drag_image.reset(image.release());
	}
	m_dragged_object.reset(object.release());
	m_scroll_direction = k_scroll_none;
	m_drag_point = t_screen_point(point.x, point.y);
	m_is_own_object = is_own_object;
	m_window.InvalidateRect(&CRect(compute_drag_rect()), FALSE);
	m_window.UpdateWindow();
	return get_drop_effect(key_state);
}

VA(0x0041e050, 0x389)
DROPEFFECT t_adv_object_listing_window_base::t_impl::on_drag_over(COleDataObject* data_object, DWORD key_state, CPoint point)
{
	if (m_dragged_object.get() == NULL)
		return DROPEFFECT_NONE;

	t_screen_point cell_size = m_window.get_cell_size();

	CRect rect(compute_drag_rect());

	m_window.InvalidateRect(&rect, FALSE);
	m_drag_point = t_screen_point(point.x, point.y);
	rect = compute_drag_rect();
	m_window.InvalidateRect(&rect, FALSE);
	m_window.UpdateWindow();

	t_scroll_direction direction = k_scroll_none;

	if (point.y <= cell_size.y / 2)
		direction = k_scroll_up;
	else if (point.y >= get_client_rect().height() - cell_size.y / 2)
		direction = k_scroll_down;
	if (direction != m_scroll_direction)
	{
		if (direction != k_scroll_none)
			m_scroll_time = GetTickCount();
		m_scroll_direction = direction;
	}
	if (m_scroll_direction != k_scroll_none)
	{
		int num_rows = (GetTickCount() - m_scroll_time) / k_scroll_delay;

		if (num_rows != 0)
		{
			m_scroll_time += num_rows * k_scroll_delay;

			UINT code = m_scroll_direction == k_scroll_up ? SB_LINEUP : SB_LINEDOWN;

			for (int i = 0; i < num_rows; i++)
				on_v_scroll(code, 0);
		}
	}
	return get_drop_effect(key_state);
}

VA(0x0041e3e0, 0x34a)
bool t_adv_object_listing_window_base::t_impl::on_drop(COleDataObject* data_object, DROPEFFECT effect, CPoint point)
{
	t_screen_point                   cell_size = m_window.get_cell_size();
	t_owned_ptr<t_editor_adv_object> object(m_dragged_object.release());

	m_drag_image.reset();

	int column = point.x / cell_size.x;
	int row = m_window.GetScrollPos(SB_VERT) + point.y / cell_size.y;
	int width = get_client_rect().width();
	int num_columns = get_grid_size(width).x;

	if (column >= num_columns)
		column = num_columns - 1;

	int index = row * num_columns + column;

	if ((effect & DROPEFFECT_MOVE) && m_is_own_object)
	{
		if (index >= m_window.get_num_objects())
			index = m_window.get_num_objects() - 1;
		m_was_moved = true;
		m_move_target = index;
	}
	else
	{
		if (index > m_window.get_num_objects())
			index = m_window.get_num_objects();
		m_window.insert_adv_object(index, std::auto_ptr<t_editor_adv_object>(object.release()));
		select_object(index);
	}
	m_window.InvalidateRect(&CRect(compute_drag_rect()), FALSE);
	m_window.UpdateWindow();
	return true;
}

VA(0x0041e730, 0x384)
void t_adv_object_listing_window_base::t_impl::on_v_scroll(UINT code, int new_pos)
{
	t_screen_point cell_size = m_window.get_cell_size();
	t_screen_rect  client_rect = get_client_rect();
	int            height = client_rect.height();
	int            num_rows = get_grid_size(client_rect.width()).y;
	int            num_visible_rows = height / cell_size.y;

	if (num_visible_rows < 1)
		num_visible_rows = 1;

	int old_pos = m_window.GetScrollPos(SB_VERT);
	int pos;

	switch (code)
	{
	case SB_LINEUP:
		pos = old_pos - 1;
		break;
	case SB_LINEDOWN:
		pos = old_pos + 1;
		if (pos + num_visible_rows > num_rows)
			pos = num_rows - num_visible_rows;
		break;
	case SB_PAGEUP:
		pos = old_pos - num_visible_rows;
		break;
	case SB_PAGEDOWN:
		pos = old_pos + num_visible_rows;
		if (pos + num_visible_rows > num_rows)
			pos = num_rows - num_visible_rows;
		break;
	case SB_TOP:
		pos = 0;
		break;
	case SB_BOTTOM:
		pos = num_rows - num_visible_rows;
		break;
	case SB_THUMBPOSITION:
	case SB_THUMBTRACK:
		pos = new_pos;
		break;
	default:
		return;
	}
	if (pos < 0)
		pos = 0;
	if (pos == old_pos)
		return;
	m_window.SetScrollPos(SB_VERT, pos);

	int           offset = (pos - old_pos) * cell_size.y;
	t_screen_rect rect;

	if (offset < height && offset > -height)
	{
		CDC dc;

		{
			CClientDC client_dc(NULL);

			dc.CreateCompatibleDC(&client_dc);
		}

		CBitmap* old_bitmap = dc.SelectObject(m_back_buffer.get());
		CRect    scroll_rect(client_rect);
		CRect    update_rect;

		dc.ScrollDC(0, -offset, &scroll_rect, &scroll_rect, NULL, &update_rect);
		rect = to_screen_rect(update_rect);
		dc.SelectObject(old_bitmap);
	}
	else
		rect = client_rect;
	draw(rect);
	m_window.InvalidateRect(NULL, FALSE);
	m_window.UpdateWindow();
	update_tool_tips();
}

void t_adv_object_listing_window_base::t_impl::redraw()
{
	draw(get_client_rect());
	m_window.InvalidateRect(NULL, FALSE);
}

VA(0x0041eac0, 0x19f)
void t_adv_object_listing_window_base::t_impl::redraw_object(int index)
{
	t_screen_rect client_rect = get_client_rect();
	t_screen_rect rect = get_object_rect(index);

	if (!intersect(client_rect, rect))
		return;
	rect = intersection(client_rect, rect);
	draw(rect);
	m_window.InvalidateRect(CRect(to_windows_rect(rect)), FALSE);
}

void t_adv_object_listing_window_base::t_impl::redraw_selection()
{
	if (m_selection != k_no_selection)
		redraw_object(m_selection);
}

VA(0x0041ece0, 0x277)
void t_adv_object_listing_window_base::t_impl::register_tool_tips()
{
	t_screen_point cell_size = m_window.get_cell_size();
	t_screen_rect  client_rect = get_client_rect();
	int            num_columns = get_grid_size(client_rect.width()).x;
	int            first_row = m_window.GetScrollPos(SB_VERT);
	int            end_row = (client_rect.height() + cell_size.y - 1) / cell_size.y + first_row;
	int            index = num_columns * first_row;

	m_first_tool = index;
	for (int row = first_row; row < end_row; row++)
	{
		for (int column = 0; column < num_columns; column++)
		{
			t_screen_rect rect(k_margin_size, m_window.get_image_size() + k_frame_size * 2);

			rect += t_screen_point(column * cell_size.x, (row - first_row) * cell_size.y);
			rect = intersection(rect, client_rect);
			m_tool_tips->AddTool(&m_window, LPSTR_TEXTCALLBACK, CRect(rect), index + 1);
			index++;
			if (index >= m_window.get_num_objects())
			{
				m_end_tool = index;
				return;
			}
		}
	}
	m_end_tool = index;
}

void t_adv_object_listing_window_base::t_impl::select_object(int index)
{
	int old_selection = m_selection;

	if (index == old_selection)
		return;
	m_selection = index;
	if (m_selection != k_no_selection)
		ensure_visible(m_selection);
	if (old_selection != k_no_selection)
		redraw_object(old_selection);
	if (m_selection != k_no_selection)
		redraw_object(m_selection);
	m_window.UpdateWindow();
}

VA(0x0041ef60, 0x1bb)
void t_adv_object_listing_window_base::t_impl::update_scroll_bar()
{
	t_screen_point cell_size = m_window.get_cell_size();
	t_screen_rect  client_rect = get_client_rect();
	int            num_rows = get_grid_size(client_rect.width()).y;
	SCROLLINFO     info;

	info.cbSize = sizeof(info);
	m_window.GetScrollInfo(SB_VERT, &info, SIF_POS);
	info.fMask = SIF_RANGE | SIF_PAGE | SIF_POS | SIF_DISABLENOSCROLL;
	info.nPage = client_rect.height() / cell_size.y;
	if (info.nPage < 1)
		info.nPage = 1;
	if (info.nPos + info.nPage > num_rows)
		info.nPos = num_rows - info.nPage;
	if (info.nPos < 0)
		info.nPos = 0;
	info.nMin = 0;
	info.nMax = num_rows - 1;
	m_window.SetScrollInfo(SB_VERT, &info);
}

void t_adv_object_listing_window_base::t_impl::update_tool_tips()
{
	clear_tool_tips();
	register_tool_tips();
}

BEGIN_MESSAGE_MAP(t_adv_object_listing_window_base, CWnd)
	ON_WM_SIZE()
	ON_WM_PAINT()
	ON_WM_VSCROLL()
	ON_WM_LBUTTONDOWN()
	ON_WM_RBUTTONDOWN()
	ON_WM_KILLFOCUS()
	ON_WM_SETFOCUS()
	ON_WM_KEYDOWN()
	ON_WM_LBUTTONDBLCLK()
	ON_WM_CONTEXTMENU()
	ON_COMMAND(ID_EDIT_PROPERTIES, OnEditProperties)
	ON_COMMAND(ID_EDIT_DELETE, OnEditDelete)
	ON_COMMAND(ID_EDIT_CUT, OnEditCut)
	ON_UPDATE_COMMAND_UI(ID_EDIT_CUT, OnUpdateEditCut)
	ON_COMMAND(ID_EDIT_COPY, OnEditCopy)
	ON_UPDATE_COMMAND_UI(ID_EDIT_COPY, OnUpdateEditCopy)
	ON_COMMAND(ID_EDIT_PASTE, OnEditPaste)
	ON_UPDATE_COMMAND_UI(ID_EDIT_PASTE, OnUpdateEditPaste)
	ON_COMMAND(ID_PASTE_OBJECT, OnPasteObject)
	ON_NOTIFY_EX(TTN_NEEDTEXT, 0, OnToolTipText)
END_MESSAGE_MAP()

VA(0x0041f130, 0x7)
void t_adv_object_listing_window_base::set_clipboard_format(UINT format)
{
	s_clipboard_format = format;
}

VA(0x0041f140, 0x6)
UINT t_adv_object_listing_window_base::get_clipboard_format()
{
	return s_clipboard_format;
}

VA(0x0041f150, 0x29b)
t_adv_object_listing_window_base::t_adv_object_listing_window_base(CWnd* parent, char const* window_name)
{
	m_impl.reset(new t_impl(*this));

	t_impl&              impl = *m_impl;
	static CString const s_class_name = AfxRegisterWndClass(CS_DBLCLKS, LoadCursor(NULL, IDC_ARROW));

	if (!CreateEx(WS_EX_CLIENTEDGE, s_class_name, window_name, WS_CHILD | WS_VSCROLL, CRect(0, 0, 0, 0), parent, 0))
		throw t_constructor_failure<t_adv_object_listing_window_base>();
	impl.m_tool_tips.reset(new CToolTipCtrl);
	if (!impl.m_tool_tips->Create(this, TTS_ALWAYSTIP))
		throw t_constructor_failure<t_adv_object_listing_window_base>("");
	impl.m_drop_target.reset(new t_drop_target(*m_impl));
	SetScrollPos(SB_VERT, 0, FALSE);
}

VA(0x0041f710, 0xeb)
t_adv_object_listing_window_base::~t_adv_object_listing_window_base()
{
}

VA(0x0041f800, 0x25e)
void t_adv_object_listing_window_base::select_object(int index)
{
	m_impl->select_object(index);
}

VA(0x0041fa60, 0x64f)
void t_adv_object_listing_window_base::OnSize(UINT nType, int cx, int cy)
{
	t_impl& impl = *m_impl;

	if (cx > 0 && cy > 0)
	{
		t_screen_point       old_size = impl.m_client_size;
		t_owned_ptr<CBitmap> bitmap(new CBitmap);

		{
			CClientDC client_dc(NULL);

			bitmap->CreateCompatibleBitmap(&client_dc, cx, cy);
		}

		t_screen_point cell_size = get_cell_size();
		t_screen_point grid_size = impl.get_grid_size(cx);
		t_screen_point old_grid_size = impl.get_grid_size(old_size.x);
		SCROLLINFO     info;

		info.cbSize = sizeof(info);
		GetScrollInfo(SB_VERT, &info, SIF_POS);

		int old_pos = info.nPos;
		int old_num_visible_rows = old_size.y / cell_size.y;

		if (old_size.y > 0 && old_num_visible_rows < 1)
			old_num_visible_rows = 1;

		int num_visible_rows = cy / cell_size.y;

		if (num_visible_rows < 1)
			num_visible_rows = 1;
		if (old_grid_size != grid_size)
		{
			// What was in the middle stays there.
			double old_top = static_cast<double>(info.nPos) / old_grid_size.y;
			double old_height = static_cast<double>(old_num_visible_rows) / old_grid_size.y;
			double height = static_cast<double>(num_visible_rows) / grid_size.y;
			double top = old_top + (old_height - height) * 0.5;
			int    pos = static_cast<int>(top * grid_size.y + 0.5);

			if (pos + num_visible_rows > grid_size.y)
				pos = grid_size.y - num_visible_rows;
			if (pos < 0)
				pos = 0;
			info.fMask = SIF_RANGE | SIF_PAGE | SIF_POS | SIF_DISABLENOSCROLL;
			info.nPos = pos;
			info.nPage = num_visible_rows;
			info.nMin = 0;
			info.nMax = grid_size.y - 1;
			SetScrollInfo(SB_VERT, &info);
			impl.m_back_buffer.reset(bitmap.release());
			impl.draw(t_screen_rect(0, 0, cx, cy));
		}
		else
		{
			int pos = old_pos;

			if (pos + num_visible_rows > old_grid_size.y)
				pos = old_grid_size.y - num_visible_rows;
			if (pos < 0)
				pos = 0;
			info.fMask = SIF_RANGE | SIF_PAGE | SIF_POS | SIF_DISABLENOSCROLL;
			info.nPos = pos;
			info.nPage = num_visible_rows;
			info.nMin = 0;
			info.nMax = old_grid_size.y - 1;
			SetScrollInfo(SB_VERT, &info);
			if (impl.m_back_buffer.get() != NULL && pos == old_pos)
			{
				int height = cy < old_size.y ? cy : old_size.y;
				int width = cx < old_size.x ? cx : old_size.x;
				CDC old_dc;
				CDC new_dc;

				{
					CClientDC client_dc(NULL);

					old_dc.CreateCompatibleDC(&client_dc);
					new_dc.CreateCompatibleDC(&client_dc);
				}
				{
					t_dc_selection<CBitmap> old_selection(old_dc, impl.m_back_buffer.get());
					t_dc_selection<CBitmap> new_selection(new_dc, bitmap.get());

					new_dc.BitBlt(0, 0, width, height, &old_dc, 0, 0, SRCCOPY);
				}
				impl.m_back_buffer.reset(bitmap.release());

				t_screen_rect right_rect(old_size.x, 0, cx, cy);
				t_screen_rect bottom_rect(0, old_size.y, cx, cy);

				if (cx > old_size.x)
				{
					bottom_rect.right = old_size.x;
					impl.draw(right_rect);
				}
				if (cy > old_size.y)
					impl.draw(bottom_rect);
			}
			else
			{
				impl.m_back_buffer.reset(bitmap.release());
				impl.draw(t_screen_rect(0, 0, cx, cy));
			}
		}
		InvalidateRect(NULL, FALSE);
		UpdateWindow();
		impl.update_tool_tips();
	}
	else
		impl.m_back_buffer.reset();
	impl.m_client_size = t_screen_point(cx, cy);
}

VA(0x004200b0, 0x15)
void t_adv_object_listing_window_base::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
	m_impl->on_v_scroll(nSBCode, nPos);
}

VA(0x004200d0, 0x5e1)
void t_adv_object_listing_window_base::OnPaint()
{
	t_impl& impl = *m_impl;
	CRgn    region;

	region.CreateRectRgn(0, 0, 0, 0);
	GetUpdateRgn(&region);

	CPaintDC paint_dc(this);
	CDC      dc;

	dc.CreateCompatibleDC(&paint_dc);

	t_dc_selection<CBitmap> selection(dc, impl.m_back_buffer.get());
	int                     size = region.GetRegionData(NULL, 0);
	std::vector<BYTE>       buffer(size);
	RGNDATA*                data = reinterpret_cast<RGNDATA*>(&buffer[0]);

	data->rdh.dwSize = sizeof(data->rdh);
	region.GetRegionData(data, size);

	RECT const* rects = reinterpret_cast<RECT const*>(data->Buffer);

	for (int i = 0; i < data->rdh.nCount; i++)
	{
		t_screen_rect rect(to_screen_rect(rects[i]));

		if (impl.m_dragged_object.get() == NULL)
		{
			paint_dc.BitBlt(rect.left, rect.top, rect.width(), rect.height(), &dc, rect.left, rect.top, SRCCOPY);
			continue;
		}

		t_screen_rect drag_rect = impl.compute_drag_rect();

		if (!intersect(drag_rect, rect))
		{
			paint_dc.BitBlt(rect.left, rect.top, rect.width(), rect.height(), &dc, rect.left, rect.top, SRCCOPY);
			continue;
		}

		// Only the part under the dragged picture needs saving before the back buffer is painted.
		t_screen_rect overlap(intersection(drag_rect, rect));
		CBitmap       background;

		background.CreateCompatibleBitmap(&dc, overlap.width(), overlap.height());

		CDC background_dc;

		background_dc.CreateCompatibleDC(&dc);

		t_dc_selection<CBitmap> background_selection(background_dc, &background);

		background_dc.BitBlt(0, 0, overlap.width(), overlap.height(), &dc, overlap.left, overlap.top, SRCCOPY);
		dc.IntersectClipRect(overlap.left, overlap.top, overlap.right, overlap.bottom);
		impl.draw_drag_image(dc, impl.m_drag_point);
		dc.SelectClipRgn(NULL);
		paint_dc.BitBlt(rect.left, rect.top, rect.width(), rect.height(), &dc, rect.left, rect.top, SRCCOPY);
		dc.BitBlt(overlap.left, overlap.top, overlap.width(), overlap.height(), &background_dc, 0, 0, SRCCOPY);
	}
}

VA(0x00420750, 0x26a)
void t_adv_object_listing_window_base::OnLButtonDown(UINT nFlags, CPoint point)
{
	t_impl& impl = *m_impl;

	SetFocus();

	int index = impl.hit_test(t_screen_point(point.x, point.y));

	impl.select_object(index);
	if (index == k_no_selection)
		return;

	std::auto_ptr<t_editor_adv_object> object(dynamic_cast<t_editor_adv_object*>(get_adv_object(index).clone().release()));
	t_adv_object_data_source          source(impl, object);

	if (source.DoDragDrop(DROPEFFECT_COPY | DROPEFFECT_MOVE) & DROPEFFECT_MOVE)
	{
		if (impl.m_was_moved)
		{
			move_adv_object(index, impl.m_move_target);
			impl.m_was_moved = false;
		}
		else
			remove_adv_object(index);
	}
}

VA(0x004209c0, 0x27b)
void t_adv_object_listing_window_base::OnRButtonDown(UINT nFlags, CPoint point)
{
	t_impl& impl = *m_impl;

	SetFocus();

	int index = impl.hit_test(t_screen_point(point.x, point.y));

	impl.select_object(index);
}

VA(0x00420c40, 0x188)
void t_adv_object_listing_window_base::OnKillFocus(CWnd* pNewWnd)
{
	m_impl->redraw_selection();
}

void t_adv_object_listing_window_base::OnSetFocus(CWnd* pOldWnd)
{
	m_impl->redraw_selection();
}

VA(0x00420dd0, 0x37c)
void t_adv_object_listing_window_base::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	t_impl& impl = *m_impl;

	switch (nChar)
	{
	case VK_DELETE:
		OnEditDelete();
		break;
	case VK_RETURN:
		OnEditProperties();
		break;
	case VK_UP:
	case VK_DOWN:
	case VK_LEFT:
	case VK_RIGHT:
		if (impl.m_selection != k_no_selection)
		{
			t_screen_point grid_size = impl.get_grid_size(impl.get_client_rect().width());
			int            row = impl.m_selection / grid_size.x;
			int            column = impl.m_selection % grid_size.x;

			switch (nChar)
			{
			case VK_UP:
				if (row > 0)
					row--;
				break;
			case VK_DOWN:
				if (row < grid_size.y - 1)
					row++;
				break;
			case VK_LEFT:
				if (column > 0)
					column--;
				break;
			case VK_RIGHT:
				if (column < grid_size.x - 1)
					column++;
				break;
			}

			int index = row * grid_size.x + column;

			if (index >= get_num_objects())
				index = get_num_objects() - 1;
			impl.select_object(index);
		}
		break;
	}
}

VA(0x00421150, 0x5d)
BOOL t_adv_object_listing_window_base::PreTranslateMessage(MSG* pMsg)
{
	switch (pMsg->message)
	{
	case WM_MOUSEMOVE:
	case WM_LBUTTONDOWN:
	case WM_LBUTTONUP:
	case WM_RBUTTONDOWN:
	case WM_RBUTTONUP:
	case WM_MBUTTONDOWN:
	case WM_MBUTTONUP:
		m_impl->m_tool_tips->RelayEvent(pMsg);
		break;
	}
	return CWnd::PreTranslateMessage(pMsg);
}

VA(0x004211b0, 0xab)
BOOL t_adv_object_listing_window_base::OnToolTipText(UINT id, NMHDR* pNMHDR, LRESULT* pResult)
{
	static char tooltip_text[200];

	int index = pNMHDR->idFrom - 1;

	if (index < 0 || index >= get_num_objects())
		return FALSE;
	strncpy(tooltip_text, get_adv_object(index).get_name().c_str(), sizeof(tooltip_text) - 1);
	tooltip_text[sizeof(tooltip_text) - 1] = 0;

	TOOLTIPTEXT* text = reinterpret_cast<TOOLTIPTEXT*>(pNMHDR);

	text->lpszText = tooltip_text;
	text->hinst = NULL;
	return TRUE;
}

VA(0x00421260, 0x14)
void t_adv_object_listing_window_base::OnLButtonDblClk(UINT nFlags, CPoint point)
{
	if (m_impl->m_selection != k_no_selection)
		m_impl->edit_object(m_impl->m_selection);
}

VA(0x00421280, 0x4c)
void t_adv_object_listing_window_base::OnContextMenu(CWnd* pWnd, CPoint point)
{
	if (m_impl->m_selection == k_no_selection)
	{
		Default();
		return;
	}
	track_adv_object_menu(*this, point, m_impl->m_context_menu_handler);
}

VA(0x004212d0, 0x6e)
t_screen_point t_adv_object_listing_window_base::get_cell_size() const
{
	return get_image_size() + t_impl::k_frame_size * 2 + t_impl::k_shadow_size + t_impl::k_margin_size * 2;
}

VA(0x00421340, 0x59)
void t_adv_object_listing_window_base::redraw()
{
	m_impl->redraw();
}

VA(0x004213a0, 0x8)
void t_adv_object_listing_window_base::update_scroll_bar()
{
	m_impl->update_scroll_bar();
}

VA(0x004213b0, 0x3b)
void t_adv_object_listing_window_base::update_tool_tips()
{
	m_impl->update_tool_tips();
}

VA(0x004213f0, 0x7)
int t_adv_object_listing_window_base::get_selection() const
{
	return m_impl->m_selection;
}

VA(0x00421400, 0xd)
void t_adv_object_listing_window_base::offset_selection(int offset)
{
	m_impl->m_selection += offset;
}

VA(0x00421410, 0x76)
void t_adv_object_listing_window_base::set_context_menu_handler(t_handler_1<CMenu*> handler)
{
	m_impl->m_context_menu_handler = handler;
}

VA(0x00421490, 0xd)
void t_adv_object_listing_window_base::set_moves_by_default(bool moves_by_default)
{
	m_impl->m_moves_by_default = moves_by_default;
}

VA(0x004214a0, 0xd)
void t_adv_object_listing_window_base::set_selection(int index)
{
	m_impl->m_selection = index;
}

VA(0x004214b0, 0x12)
void t_adv_object_listing_window_base::OnEditProperties()
{
	if (m_impl->m_selection != k_no_selection)
		m_impl->edit_object(m_impl->m_selection);
}

VA(0x004214d0, 0x15)
void t_adv_object_listing_window_base::OnEditDelete()
{
	if (m_impl->m_selection != k_no_selection)
		remove_adv_object(m_impl->m_selection);
}

VA(0x004214f0, 0x19)
t_editor_adv_object const* t_adv_object_listing_window_base::get_selected_object() const
{
	if (m_impl->m_selection == k_no_selection)
		return NULL;
	return &get_adv_object(m_impl->m_selection);
}

VA(0x00421510, 0x49)
void t_adv_object_listing_window_base::OnEditCut()
{
	if (!supports_object_clipboard())
		return;

	t_impl& impl = *m_impl;

	if (impl.m_selection == k_no_selection)
		return;
	if (copy_to_clipboard(*this, get_adv_object(impl.m_selection), s_clipboard_format))
		remove_adv_object(impl.m_selection);
}

VA(0x00421560, 0x37)
void t_adv_object_listing_window_base::OnUpdateEditCut(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(supports_object_clipboard() && m_impl->m_selection != k_no_selection);
}

VA(0x004215a0, 0x35)
void t_adv_object_listing_window_base::OnEditCopy()
{
	if (!supports_object_clipboard())
		return;

	t_impl& impl = *m_impl;

	if (impl.m_selection == k_no_selection)
		return;
	copy_to_clipboard(*this, get_adv_object(impl.m_selection), s_clipboard_format);
}

void t_adv_object_listing_window_base::OnUpdateEditCopy(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(supports_object_clipboard() && m_impl->m_selection != k_no_selection);
}

// Evidence: get_num_objects() is called twice, and VC6 merges the two assignments. With the two
// conditions in one the calls have other registers.
VA(0x004215e0, 0x228)
void t_adv_object_listing_window_base::OnEditPaste()
{
	if (!supports_object_clipboard())
		return;

	std::auto_ptr<t_editor_adv_object> object
		= paste_from_clipboard(*this, k_adv_object_source_paste, s_clipboard_format);

	if (object.get() == NULL)
		return;

	int selection = get_selection();
	int index;

	if (selection == k_no_selection)
		index = get_num_objects();
	else
	{
		index = selection + 1;
		if (index > get_num_objects())
			index = get_num_objects();
	}
	insert_adv_object(index, object);
	m_impl->select_object(index);
	SetFocus();
	m_impl->redraw();
}

VA(0x00421810, 0x84)
void t_adv_object_listing_window_base::OnUpdateEditPaste(CCmdUI* pCmdUI)
{
	std::auto_ptr<t_editor_adv_object> object
		= paste_from_clipboard(*this, k_adv_object_source_paste_test, s_clipboard_format);

	pCmdUI->Enable(object.get() != NULL);
}

VA(0x004218a0, 0x5)
void t_adv_object_listing_window_base::OnPasteObject()
{
	OnEditPaste();
}
