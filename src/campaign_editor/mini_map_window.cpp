#include "stdafx.h"

#include "mini_map_window.h"

#include <map>
#include <stdexcept>
#include <vector>

#include "campaign_doc.h"
#include "campaign_editor_strings.h"
#include "constructor_failure.h"
#include "editor_adventure_map.h"
#include "editor_campaign.h"
#include "map_window.h"
#include "mfc_dib_section.h"
#include "mfc_screen_rect.h"
#include "mini_map_renderer.h"
#include "obstacle_brush_layer_map.h"
#include "obstacle_paint_brush.h"
#include "shared_ptr.h"
#include "tile_height.h"

namespace
{

int const k_mini_map_size = 150;

class t_mini_map_inner_window : public CWnd, private t_campaign_doc_body_viewer, private t_mini_map_renderer_client
{
public:
	static DWORD const k_style;
	static DWORD const k_extended_style;

	t_mini_map_inner_window(t_mini_map_window& window, t_mini_map_window_client& client);
	virtual ~t_mini_map_inner_window();

	void clear()
	{
		if (m_document == NULL)
			return;
		m_renderer.reset();
		m_document->get_body().remove_viewer(*this);
		m_document = NULL;
		m_map_id = -1;
		m_adventure_map = NULL;
		Invalidate(FALSE);
		UpdateWindow();
	}
	void move_view(t_screen_point const& pos)
	{
		m_renderer->set_viewport_rect(t_screen_rect(pos, m_renderer->get_viewport_rect().size()));
		UpdateWindow();
	}
	void refresh()
	{
		update_obstacle_brush_layers();
		t_mini_map_renderer::refresh(get_map());
	}
	void resize_view(t_screen_point const& pos, t_screen_point const& size)
	{
		m_renderer->set_viewport_rect(t_screen_rect(pos, size));
		UpdateWindow();
	}
	void set_map(t_campaign_doc& document, int map_id, t_screen_point const& view_pos, t_screen_point const& view_size,
	             int level);
	void set_view_level(int level)
	{
		if (m_document == NULL)
			return;
		m_renderer->set_view_level(level);
		UpdateWindow();
	}

protected:
	afx_msg void OnPaint();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnCaptureChanged(CWnd* pWnd);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	DECLARE_MESSAGE_MAP()

private:
	typedef t_mfc_dib_section<unsigned short> t_back_buffer;

	// The place of the view whose middle is at the point.
	t_screen_point get_view_pos(t_screen_point point) const;

	virtual t_shared_ptr<t_abstract_bitmap<unsigned short> > create_back_buffer(t_screen_point const& size);
	virtual void on_adv_object_moved(int map_id, int object_id, int level, t_vector_set<t_map_point_2d> const& points,
	                                 std::map<int, int> const& height_changes);
	virtual void on_adv_object_placed(int map_id, int object_id, int level, t_vector_set<t_map_point_2d> const& points,
	                                  std::map<int, int> const& height_changes);
	virtual void on_closing();
	virtual void on_multiple_adv_objects_placed(int map_id, t_vector_set<int> const& object_ids,
	                                            std::vector<t_vector_set<t_map_point_2d> > const& points,
	                                            std::map<int, int> const&                         height_changes);
	virtual void on_num_levels_changed(int map_id);
	virtual void on_obstacle_area_changed(int map_id);
	virtual void on_rect_dirtied(t_screen_rect const& rect);
	virtual void on_redo();
	virtual void on_adv_object_moved(int map_id, int object_id);
	virtual void on_adv_object_placed(int map_id, int object_id);
	virtual void on_moving_adv_object(int map_id, int object_id);
	virtual void on_removing_adv_object(int map_id, int object_id);
	virtual void on_removing_multiple_adv_objects(int map_id, t_vector_set<int> const& object_ids);
	virtual void on_rock_terrain_changed(int map_id, int level, t_vector_set<t_map_point_2d> const& points,
	                                     t_vector_set<int> const& object_ids);
	virtual void on_terrain_changed(int map_id, int level, t_vector_set<t_map_point_2d> const& points);
	virtual void on_terrain_changed(int map_id, int level, t_vector_set<t_map_point_2d> const& points,
	                                std::map<int, int> const& height_changes);
	virtual void on_undo();

	t_editor_adventure_map const& get_map() const
	{
		return *m_adventure_map;
	}
	// Undo and redo can remove the displayed level.
	void update_map()
	{
		if (m_renderer->get_view_level() >= get_map().get_num_levels())
		{
			int level = m_renderer->get_view_level();

			while (level >= m_adventure_map->get_num_levels())
				level--;
			m_renderer->set_view_level(level);
		}
		refresh();
		UpdateWindow();
	}
	void update_obstacle_brush_layers();

	t_mini_map_window&               m_window;
	t_mini_map_window_client&        m_client;
	t_campaign_doc*                  m_document; // NULL when no map is open
	int                              m_map_id;
	t_editor_adventure_map const*    m_adventure_map;
	t_shared_ptr<t_back_buffer>      m_back_buffer;
	t_owned_ptr<t_mini_map_renderer> m_renderer;
	bool                             m_is_dragging;
}; // SIZE(t_mini_map_inner_window, 0x6c)

} // namespace

BEGIN_MESSAGE_MAP(t_mini_map_inner_window, CWnd)
	ON_WM_PAINT()
	ON_WM_SIZE()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_MOUSEMOVE()
	ON_WM_CAPTURECHANGED()
END_MESSAGE_MAP()

// Evidence: both values stand between the two message maps (0x7481c8), where no code reads them.
DWORD const t_mini_map_inner_window::k_style = WS_CHILD | WS_VISIBLE;
DWORD const t_mini_map_inner_window::k_extended_style = WS_EX_CLIENTEDGE;

VA(0x005fe7f0, 0x1a1)
t_mini_map_inner_window::t_mini_map_inner_window(t_mini_map_window& window, t_mini_map_window_client& client)
	: m_window(window), m_client(client), m_document(NULL), m_map_id(-1), m_adventure_map(NULL), m_is_dragging(false)
{
	static CString const s_class_string = AfxRegisterWndClass(CS_DBLCLKS, LoadCursor(NULL, IDC_ARROW));

	if (!CreateEx(k_extended_style, s_class_string, NULL, k_style, CRect(0, 0, 0, 0), &m_window, 0))
		throw t_constructor_failure<t_mini_map_inner_window>();
}

VA(0x005feb40, 0xc5)
t_mini_map_inner_window::~t_mini_map_inner_window()
{
}

VA(0x005fec10, 0x244)
void t_mini_map_inner_window::set_map(t_campaign_doc& document, int map_id, t_screen_point const& view_pos,
                                      t_screen_point const& view_size, int level)
{
	if (&document == m_document && map_id == m_map_id && level == m_renderer->get_view_level()
	    && t_screen_rect(view_pos, view_size) == m_renderer->get_viewport_rect())
		return;
	if (m_document != NULL)
		m_document->get_body().remove_viewer(*this);
	m_document = &document;
	m_map_id = map_id;
	m_adventure_map = &document.get_campaign().get_map(map_id);
	m_renderer.reset(new t_mini_map_renderer(*this, get_map(), -1));
	m_renderer->set_view_level(level);
	m_renderer->set_viewport_rect(t_screen_rect(view_pos, view_size));

	CRect rect;

	GetClientRect(&rect);
	m_renderer->resize(t_screen_point(rect.Width(), rect.Height()));
	update_obstacle_brush_layers();
	UpdateWindow();
	m_document->get_body().add_viewer(*this);
}

VA(0x005fee60, 0x1ca)
void t_mini_map_inner_window::OnPaint()
{
	CPaintDC dc(this);
	CRect    rect;

	dc.GetClipBox(&rect);
	if (m_document != NULL)
	{
		m_renderer->update(to_screen_rect(rect));

		CDC memory_dc;

		memory_dc.CreateCompatibleDC(&dc);

		CBitmap* old_bitmap = memory_dc.SelectObject(m_back_buffer.get());

		dc.BitBlt(rect.left, rect.top, rect.Width(), rect.Height(), &memory_dc, rect.left, rect.top, SRCCOPY);
		memory_dc.SelectObject(old_bitmap);
	}
	else
	{
		CBrush  brush(GetSysColor(COLOR_WINDOW));
		CBrush* old_brush = dc.SelectObject(&brush);

		dc.PatBlt(rect.left, rect.top, rect.Width(), rect.Height(), PATCOPY);
		dc.SelectObject(old_brush);
	}
}

VA(0x005ff030, 0x198)
void t_mini_map_inner_window::OnSize(UINT nType, int cx, int cy)
{
	if (cx > 0 && cy > 0)
		m_back_buffer = t_shared_ptr<t_back_buffer>(new t_back_buffer(cx, cy));
	else
		m_back_buffer = t_shared_ptr<t_back_buffer>(NULL);
	if (m_document != NULL)
		m_renderer->resize(t_screen_point(cx, cy));
}

VA(0x005ff1d0, 0x69)
void t_mini_map_inner_window::OnLButtonDown(UINT nFlags, CPoint point)
{
	if (m_document == NULL)
		return;
	SetCapture();
	m_is_dragging = true;

	t_screen_point pos = get_view_pos(t_screen_point(point.x, point.y));

	if (pos != m_renderer->get_viewport_rect().top_left())
		m_client.on_view_moved(m_window, pos);
}

VA(0x005ff240, 0x10)
void t_mini_map_inner_window::OnLButtonUp(UINT nFlags, CPoint point)
{
	if (m_is_dragging)
		ReleaseCapture();
}

VA(0x005ff250, 0x7)
void t_mini_map_inner_window::OnCaptureChanged(CWnd* pWnd)
{
	m_is_dragging = false;
}

VA(0x005ff260, 0x4f)
void t_mini_map_inner_window::OnMouseMove(UINT nFlags, CPoint point)
{
	if (!m_is_dragging)
		return;

	t_screen_point pos = get_view_pos(t_screen_point(point.x, point.y));

	if (pos != m_renderer->get_viewport_rect().top_left())
		m_client.on_view_moved(m_window, pos);
}

VA(0x005ff2b0, 0xaf)
t_screen_point t_mini_map_inner_window::get_view_pos(t_screen_point point) const
{
	t_screen_point map_size = m_adventure_map->get_view_size();
	t_screen_point size = m_renderer->get_viewport_rect().size();
	t_screen_point pos = m_renderer->mini_to_view(point) - size / 2;

	if (pos.x < 0)
		pos.x = 0;
	else if (pos.x + size.x > map_size.x)
		pos.x = map_size.x - size.x;
	if (pos.y < -k_max_tile_height)
		pos.y = -k_max_tile_height;
	else if (pos.y + size.y > map_size.y)
		pos.y = map_size.y - size.y;
	return pos;
}

VA(0x005ff360, 0x2c)
t_shared_ptr<t_abstract_bitmap<unsigned short> > t_mini_map_inner_window::create_back_buffer(t_screen_point const& size)
{
	return m_back_buffer;
}

VA(0x005ff390, 0x31)
void t_mini_map_inner_window::on_adv_object_moved(int map_id, int object_id, int level,
                                                  t_vector_set<t_map_point_2d> const& points,
                                                  std::map<int, int> const&           height_changes)
{
	on_adv_object_moved(map_id, object_id);
	on_terrain_changed(map_id, level, points, height_changes);
}

VA(0x005ff3d0, 0x31)
void t_mini_map_inner_window::on_adv_object_placed(int map_id, int object_id, int level,
                                                   t_vector_set<t_map_point_2d> const& points,
                                                   std::map<int, int> const&           height_changes)
{
	on_adv_object_placed(map_id, object_id);
	on_terrain_changed(map_id, level, points, height_changes);
}

VA(0x005ff410, 0x65)
void t_mini_map_inner_window::on_closing()
{
	clear();
}

VA(0x005ff480, 0x6b)
void t_mini_map_inner_window::on_multiple_adv_objects_placed(int map_id, t_vector_set<int> const& object_ids,
                                                             std::vector<t_vector_set<t_map_point_2d> > const& points,
                                                             std::map<int, int> const&                         height_changes)
{
	if (map_id != m_map_id)
		return;

	t_vector_set<int>::const_iterator iterator;

	for (iterator = object_ids.begin(); iterator != object_ids.end(); iterator++)
		on_adv_object_placed(map_id, *iterator);
	for (int level = 0; level < points.size(); level++)
		on_terrain_changed(map_id, level, points[level], height_changes);
}

VA(0x005ff4f0, 0x16)
void t_mini_map_inner_window::on_num_levels_changed(int map_id)
{
	if (map_id == m_map_id)
		update_obstacle_brush_layers();
}

void t_mini_map_inner_window::on_obstacle_area_changed(int map_id)
{
	if (map_id == m_map_id)
		update_obstacle_brush_layers();
}

VA(0x005ff510, 0x4f)
void t_mini_map_inner_window::on_rect_dirtied(t_screen_rect const& rect)
{
	InvalidateRect(CRect(to_windows_rect(rect)), FALSE);
}

VA(0x005ff560, 0x67)
void t_mini_map_inner_window::on_redo()
{
	update_map();
}

VA(0x005ff5d0, 0x1a)
void t_mini_map_inner_window::on_adv_object_moved(int map_id, int object_id)
{
	if (map_id == m_map_id)
		t_mini_map_renderer::on_adv_object_moved(get_map(), object_id);
}

void t_mini_map_inner_window::on_adv_object_placed(int map_id, int object_id)
{
	if (map_id == m_map_id)
		t_mini_map_renderer::on_adv_object_placed(get_map(), object_id);
}

void t_mini_map_inner_window::on_moving_adv_object(int map_id, int object_id)
{
	if (map_id == m_map_id)
		t_mini_map_renderer::on_moving_adv_object(get_map(), object_id);
}

void t_mini_map_inner_window::on_removing_adv_object(int map_id, int object_id)
{
	if (map_id == m_map_id)
		t_mini_map_renderer::on_removing_adv_object(get_map(), object_id);
}

VA(0x005ff5f0, 0x33)
void t_mini_map_inner_window::on_removing_multiple_adv_objects(int map_id, t_vector_set<int> const& object_ids)
{
	if (map_id != m_map_id)
		return;

	t_vector_set<int>::const_iterator iterator;
	t_vector_set<int>::const_iterator end = object_ids.end();

	for (iterator = object_ids.begin(); iterator != end; iterator++)
		t_mini_map_renderer::on_removing_adv_object(get_map(), *iterator);
}

VA(0x005ff630, 0x44)
void t_mini_map_inner_window::on_rock_terrain_changed(int map_id, int level, t_vector_set<t_map_point_2d> const& points,
                                                      t_vector_set<int> const& object_ids)
{
	if (map_id != m_map_id)
		return;

	t_vector_set<int>::const_iterator iterator;
	t_vector_set<int>::const_iterator end = object_ids.end();

	for (iterator = object_ids.begin(); iterator != end; iterator++)
		t_mini_map_renderer::on_removing_adv_object(get_map(), *iterator);
	t_mini_map_renderer::on_terrain_changed(get_map(), level, points);
}

VA(0x005ff680, 0x1f)
void t_mini_map_inner_window::on_terrain_changed(int map_id, int level, t_vector_set<t_map_point_2d> const& points)
{
	if (map_id == m_map_id)
		t_mini_map_renderer::on_terrain_changed(get_map(), level, points);
}

VA(0x005ff6a0, 0x1f)
void t_mini_map_inner_window::on_terrain_changed(int map_id, int level, t_vector_set<t_map_point_2d> const& points,
                                                 std::map<int, int> const& height_changes)
{
	if (map_id == m_map_id)
		t_mini_map_renderer::on_terrain_changed(get_map(), level, points);
}

void t_mini_map_inner_window::on_undo()
{
	update_map();
}

// Shows where the brush for obstacles has its layers.
VA(0x005ff6c0, 0xc1)
void t_mini_map_inner_window::update_obstacle_brush_layers()
{
	if (m_adventure_map == NULL)
		return;

	t_obstacle_paint_brush const*             brush = t_map_window::get_obstacle_brush();
	t_counted_ptr<t_obstacle_brush_layer_map> layer_map;

	if (brush != NULL)
		layer_map = brush->create_layer_map(*m_adventure_map, true);
	if (layer_map.get() != NULL)
		t_mini_map_renderer::set_obstacle_brush_layer_map(*m_adventure_map, *layer_map);
	else
		t_mini_map_renderer::clear_obstacle_brush_layer_map(*m_adventure_map);
}

class t_mini_map_window::t_inner_window : public t_mini_map_inner_window
{
public:
	t_inner_window(t_mini_map_window& window, t_mini_map_window_client& client)
		: t_mini_map_inner_window(window, client)
	{
	}
}; // SIZE(t_mini_map_window::t_inner_window, 0x6c)

BEGIN_MESSAGE_MAP(t_mini_map_window, t_fixed_size_control_bar)
	ON_WM_SIZE()
END_MESSAGE_MAP()

static CSize get_window_size()
{
	CRect rect(0, 0, k_mini_map_size, k_mini_map_size);

	AdjustWindowRectEx(&rect, t_mini_map_inner_window::k_style, FALSE, t_mini_map_inner_window::k_extended_style);
	return rect.Size();
}

static t_fixed_size_control_bar::t_creation_info get_creation_info(CWnd* parent, UINT id)
{
	static CString const s_class_string = AfxRegisterWndClass(
		CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW, LoadCursor(NULL, IDC_ARROW), reinterpret_cast<HBRUSH>(COLOR_3DFACE + 1));
	t_fixed_size_control_bar::t_creation_info info;

	info.class_name = s_class_string;
	info.window_name = k_mini_map_caption_str.c_str();
	info.id = id;
	info.style = WS_CHILD | WS_VISIBLE | CBRS_LEFT | CBRS_TOOLTIPS;
	info.extended_style = k_sec_bar_own_borders | k_sec_bar_gripper | k_sec_bar_close_button | k_sec_bar_expand_button;

	info.size = get_window_size();
	info.parent = parent;
	return info;
}

VA(0x005ff7a0, 0x1a5)
t_mini_map_window::t_mini_map_window(CWnd* parent, UINT id, t_mini_map_window_client& client)
	: t_fixed_size_control_bar(get_creation_info(parent, id))
{
	m_inner_window.reset(new t_inner_window(*this, client));
}

VA(0x005ffa80, 0x5b)
t_mini_map_window::~t_mini_map_window()
{
}

VA(0x005ffae0, 0x68)
void t_mini_map_window::clear()
{
	m_inner_window->clear();
}

VA(0x005ffb50, 0x5e)
void t_mini_map_window::move_view(t_screen_point const& pos)
{
	m_inner_window->move_view(pos);
}

VA(0x005ffbb0, 0x17)
void t_mini_map_window::refresh()
{
	m_inner_window->refresh();
}

VA(0x005ffbd0, 0x50)
void t_mini_map_window::resize_view(t_screen_point const& pos, t_screen_point const& size)
{
	m_inner_window->resize_view(pos, size);
}

VA(0x005ffc20, 0x27)
void t_mini_map_window::set_map(t_campaign_doc& document, int map_id, t_screen_point const& view_pos,
                                t_screen_point const& view_size, int level)
{
	m_inner_window->set_map(document, map_id, view_pos, view_size, level);
}

VA(0x005ffc50, 0x29)
void t_mini_map_window::set_view_level(int level)
{
	m_inner_window->set_view_level(level);
}

VA(0x005ffc90, 0x57)
void t_mini_map_window::OnSize(UINT nType, int cx, int cy)
{
	CRect rect;

	t_fixed_size_control_bar::OnSize(nType, cx, cy);
	calc_client_rect(rect);
	m_inner_window->MoveWindow(rect);
}
