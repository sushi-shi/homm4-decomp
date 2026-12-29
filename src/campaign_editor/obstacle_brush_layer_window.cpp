#include "stdafx.h"

#include "obstacle_brush_layer_window.h"

#include <iterator>
#include <limits.h>
#include <list>
#include <stdio.h>
#include <string.h>
#include <typeinfo>
#include <vector>

#include "abstract_bitmap.h"
#include "campaign_editor_strings.h"
#include "editor_adv_object.h"
#include "enter_string.h"
#include "function_1_handler.h"
#include "function_handler.h"
#include "mfc_dc_state.h"
#include "mfc_dib_section.h"
#include "object_thumbnail_cache.h"
#include "obstacle_paint_brush.h"
#include "replace_keywords.h"
#include "resource.h"
#include "shared_ptr.h"
#include "streambuf_operators.h"

namespace
{
	int const k_weight_text_capacity = 100;

	t_screen_point const k_weight_size(60, 10);

	// The thumbnails ask for their objects when they are made.
	VA(0x00605d50, 0x5)
	void get_object(t_obstacle_paint_brush_layer_entry const& entry, t_editor_adv_object const*& object)
	{
		object = entry.get_object();
	}

	// Adds to the menu of an obstacle what only this window has.
	VA(0x00606fe0, 0x38)
	void add_menu_items(CMenu* menu)
	{
		menu->AppendMenu(MF_STRING, ID_CHANGE_FILL_FACTOR, k_context_menu_weight_str.c_str());
	}
}

class t_obstacle_brush_layer_window::t_impl
{
public:
	t_impl(t_obstacle_brush_layer_window& window, t_obstacle_paint_brush_layer& layer);

	void draw(t_abstract_bitmap<unsigned short>& dest, t_screen_point const& dest_point,
	          t_abstract_bitmap<unsigned short> const& source)
	{
		::draw(dest, dest_point, source, source.get_rect());
	}
	t_obstacle_paint_brush_layer& get_layer() const
	{
		return m_layer;
	}
	t_abstract_bitmap<unsigned short> const& get_thumbnail(int index, bool is_selected);
	void                                     insert(int index, std::auto_ptr<t_editor_adv_object> object);
	void                                     move(int index, int new_index);
	void                                     on_change_fill_factor();
	void                                     remove(int index);
	void                                     replace(int index, std::auto_ptr<t_editor_adv_object> object);

	typedef t_shared_ptr<t_abstract_bitmap<unsigned short> > t_picture;

	t_obstacle_paint_brush_layer&  m_layer;
	t_obstacle_brush_layer_window& m_window;
	std::vector<t_thumbnail_cache> m_thumbnails;
	std::vector<t_thumbnail_cache> m_selected_thumbnails;
	// The thumbnails with the weights below them. A picture is null until it is shown.
	std::vector<t_picture> m_pictures;
	std::vector<t_picture> m_selected_pictures;
}; // SIZE(t_obstacle_brush_layer_window::t_impl, 0x48)

VA(0x00605990, 0x3b7)
t_obstacle_brush_layer_window::t_impl::t_impl(t_obstacle_brush_layer_window& window, t_obstacle_paint_brush_layer& layer)
	: m_layer(layer), m_window(window)
{
	t_obstacle_paint_brush_layer::t_entry_list& entries = m_layer.get_entries();

	m_thumbnails.reserve(entries.size());
	m_selected_thumbnails.reserve(entries.size());

	t_obstacle_paint_brush_layer::t_entry_list::iterator entry;

	for (entry = entries.begin(); entry != entries.end(); ++entry)
	{
		m_thumbnails.push_back(
			t_thumbnail_cache(add_1st_argument<t_obstacle_paint_brush_layer_entry const&, t_editor_adv_object const*&>(
			                      function_2_handler(get_object), *entry),
			                  false, k_adv_object_thumbnail_size));
		m_selected_thumbnails.push_back(
			t_thumbnail_cache(add_1st_argument<t_obstacle_paint_brush_layer_entry const&, t_editor_adv_object const*&>(
			                      function_2_handler(get_object), *entry),
			                  true, k_adv_object_thumbnail_size));
	}
	m_pictures.resize(entries.size());
	m_selected_pictures.resize(entries.size());
}

VA(0x00605d60, 0x556)
t_abstract_bitmap<unsigned short> const& t_obstacle_brush_layer_window::t_impl::get_thumbnail(int index, bool is_selected)
{
	t_picture& picture = (is_selected ? m_selected_pictures : m_pictures)[index];

	if (picture.get() == NULL)
	{
		static t_screen_point const k_picture_size(k_adv_object_thumbnail_size + t_screen_point(0, k_weight_size.y));

		picture = new t_memory_bitmap<unsigned short>(k_picture_size.x, k_picture_size.y);

		std::vector<t_thumbnail_cache>&          thumbnails = is_selected ? m_selected_thumbnails : m_thumbnails;
		t_abstract_bitmap<unsigned short> const& thumbnail = *thumbnails[index].get();

		draw(*picture, t_screen_point(0, 0), thumbnail);

		t_mfc_dib_section<unsigned short> image(k_weight_size.x, k_weight_size.y);
		CDC                               dc;

		dc.CreateCompatibleDC(NULL);

		t_dc_selection<CBitmap> image_selection(dc, &image);
		char                    text[k_weight_text_capacity];

		sprintf(text, "%d", get_layer().get_entry(index).get_frequency());

		CFont font;

		{
			CFont   gui_font;
			LOGFONT description;

			gui_font.CreateStockObject(DEFAULT_GUI_FONT);
			if (gui_font.GetLogFont(&description) == 0)
				font.CreateStockObject(DEFAULT_GUI_FONT);
			else
			{
				description.lfHeight = k_weight_size.y;
				font.CreateFontIndirect(&description);
			}
		}

		t_dc_selection<CFont> font_selection(dc, &font);
		CRect                 rect(0, 0, k_weight_size.x, k_weight_size.y);

		dc.SetTextAlign(TA_CENTER);
		dc.SetBkColor(GetSysColor(is_selected ? COLOR_HIGHLIGHT : COLOR_WINDOW));
		dc.SetTextColor(GetSysColor(is_selected ? COLOR_HIGHLIGHTTEXT : COLOR_WINDOWTEXT));
		dc.ExtTextOut(k_weight_size.x / 2, 0, ETO_OPAQUE, &rect, text, strlen(text), NULL);

		static t_screen_point const k_weight_pos(0, k_adv_object_thumbnail_size.y);

		draw(*picture, k_weight_pos, image);
	}
	return *picture;
}

VA(0x006062e0, 0x277)
void t_obstacle_brush_layer_window::t_impl::insert(int index, std::auto_ptr<t_editor_adv_object> object)
{
	t_obstacle_paint_brush_layer::t_entry_list::iterator entry;

	entry = m_layer.add_entry(index, t_obstacle_paint_brush_layer_entry(object));

	m_thumbnails.insert(
		m_thumbnails.begin() + index,
		t_thumbnail_cache(add_1st_argument<t_obstacle_paint_brush_layer_entry const&, t_editor_adv_object const*&>(
		                      function_2_handler(get_object), *entry),
		                  false, k_adv_object_thumbnail_size));
	m_selected_thumbnails.insert(
		m_selected_thumbnails.begin() + index,
		t_thumbnail_cache(add_1st_argument<t_obstacle_paint_brush_layer_entry const&, t_editor_adv_object const*&>(
		                      function_2_handler(get_object), *entry),
		                  true, k_adv_object_thumbnail_size));
	m_pictures.insert(m_pictures.begin() + index);
	m_selected_pictures.insert(m_selected_pictures.begin() + index);
	if (index <= m_window.get_selection())
		m_window.offset_selection(1);
	m_window.update_scroll_bar();
	m_window.redraw();
	m_window.update_tool_tips();
}

VA(0x00606560, 0x310)
void t_obstacle_brush_layer_window::t_impl::move(int index, int new_index)
{
	m_layer.move_entry(index, new_index);

	t_thumbnail_cache thumbnail = m_thumbnails[index];
	t_thumbnail_cache selected_thumbnail = m_selected_thumbnails[index];
	t_picture         picture = m_pictures[index];
	t_picture         selected_picture = m_selected_pictures[index];

	int i = index;

	if (index < new_index)
	{
		for (; i < new_index; i++)
		{
			m_thumbnails[i] = m_thumbnails[i + 1];
			m_selected_thumbnails[i] = m_selected_thumbnails[i + 1];
			m_pictures[i] = m_pictures[i + 1];
			m_selected_pictures[i] = m_selected_pictures[i + 1];
		}
	}
	else
	{
		for (; i > new_index; i--)
		{
			m_thumbnails[i] = m_thumbnails[i - 1];
			m_selected_thumbnails[i] = m_selected_thumbnails[i - 1];
			m_pictures[i] = m_pictures[i - 1];
			m_selected_pictures[i] = m_selected_pictures[i - 1];
		}
	}
	m_thumbnails[new_index] = thumbnail;
	m_selected_thumbnails[new_index] = selected_thumbnail;
	m_pictures[new_index] = picture;
	m_selected_pictures[new_index] = selected_picture;
	if (m_window.get_selection() == index)
		m_window.set_selection(new_index);
	else if (new_index > index)
	{
		if (m_window.get_selection() > index && m_window.get_selection() <= new_index)
			m_window.offset_selection(-1);
	}
	else
	{
		if (m_window.get_selection() < index && m_window.get_selection() >= new_index)
			m_window.offset_selection(1);
	}
	m_window.redraw();
}

VA(0x00606870, 0x210)
void t_obstacle_brush_layer_window::t_impl::on_change_fill_factor()
{
	int index = m_window.get_selection();

	if (index == -1)
		return;

	t_obstacle_paint_brush_layer_entry& entry = m_layer.get_entry(index);
	int                                 weight = entry.get_frequency();
	std::string title = replace_keywords(k_enter_weight_title, "%object", entry.get_object()->get_name());

	if (enter_number(&m_window, weight, title, k_enter_weight_text, 1, INT_MAX) && weight != entry.get_frequency())
	{
		entry.set_frequency(weight);
		m_pictures[index] = NULL;
		m_selected_pictures[index] = NULL;
		m_window.redraw();
	}
}

VA(0x00606a80, 0x189)
void t_obstacle_brush_layer_window::t_impl::remove(int index)
{
	m_layer.remove_entry(index);
	m_thumbnails.erase(m_thumbnails.begin() + index);
	m_selected_thumbnails.erase(m_selected_thumbnails.begin() + index);
	m_pictures.erase(m_pictures.begin() + index);
	m_selected_pictures.erase(m_selected_pictures.begin() + index);
	if (m_window.get_selection() == index)
		m_window.set_selection(-1);
	m_window.update_scroll_bar();
	m_window.redraw();
	m_window.update_tool_tips();
}

VA(0x00606c10, 0x214)
void t_obstacle_brush_layer_window::t_impl::replace(int index, std::auto_ptr<t_editor_adv_object> object)
{
	t_obstacle_paint_brush_layer_entry& entry = m_layer.get_entry(index);

	entry.set_object(*object);
	m_thumbnails[index] =
		t_thumbnail_cache(add_1st_argument<t_obstacle_paint_brush_layer_entry const&, t_editor_adv_object const*&>(
		                      function_2_handler(get_object), entry),
		                  false, k_adv_object_thumbnail_size);
	m_selected_thumbnails[index] =
		t_thumbnail_cache(add_1st_argument<t_obstacle_paint_brush_layer_entry const&, t_editor_adv_object const*&>(
		                      function_2_handler(get_object), entry),
		                  true, k_adv_object_thumbnail_size);
	m_pictures[index] = NULL;
	m_selected_pictures[index] = NULL;
	m_window.redraw();
}

BEGIN_MESSAGE_MAP(t_obstacle_brush_layer_window, t_adv_object_listing_window_base)
	ON_COMMAND(ID_CHANGE_FILL_FACTOR, OnChangeFillFactor)
END_MESSAGE_MAP()

VA(0x00606e40, 0x195)
t_obstacle_brush_layer_window::t_obstacle_brush_layer_window(CWnd* parent, t_obstacle_paint_brush_layer& layer)
	: t_adv_object_listing_window_base(parent, "")
{
	set_moves_by_default(false);
	set_context_menu_handler(function_1_handler(add_menu_items));
	m_impl.reset(new t_impl(*this, layer));
	ShowWindow(SW_SHOW);
}

VA(0x00607040, 0x12c)
t_obstacle_brush_layer_window::~t_obstacle_brush_layer_window()
{
}

VA(0x00607170, 0x2d)
t_editor_adv_object& t_obstacle_brush_layer_window::get_adv_object(int index)
{
	return *m_impl->m_layer.get_entry(index).get_object();
}

t_editor_adv_object const& t_obstacle_brush_layer_window::get_adv_object(int index) const
{
	return *m_impl->m_layer.get_entry(index).get_object();
}

VA(0x006071a0, 0x57)
t_screen_point t_obstacle_brush_layer_window::get_image_size() const
{
	static t_screen_point const k_image_size = k_adv_object_thumbnail_size + t_screen_point(0, k_weight_size.y);

	return k_image_size;
}

VA(0x00607210, 0x9)
int t_obstacle_brush_layer_window::get_num_objects() const
{
	return m_impl->m_layer.get_entries().size();
}

VA(0x00607220, 0x15)
t_abstract_bitmap<unsigned short> const& t_obstacle_brush_layer_window::get_thumbnail(int index, bool is_selected)
{
	return m_impl->get_thumbnail(index, is_selected);
}

VA(0x00607240, 0x63)
void t_obstacle_brush_layer_window::insert_adv_object(int index, std::auto_ptr<t_editor_adv_object> object)
{
	m_impl->insert(index, object);
}

// Retail bug: an object of the window with another layer counts as one of this window, because
// the comparisons of the process and the layer cannot make the result false any more.
VA(0x006072b0, 0x161)
bool t_obstacle_brush_layer_window::is_own_drag_data(std::streambuf& stream) const
{
	bool result = false;

	try
	{
		std::string name;

		stream >> name;
		result = name == typeid(t_obstacle_paint_brush_layer).name();
		if (result && get<DWORD>(stream) == GetCurrentProcessId()
		    && get<t_obstacle_paint_brush_layer const*>(stream) == &m_impl->m_layer)
			result = true;
	}
	catch (...)
	{
	}
	return result;
}

VA(0x00607420, 0x15)
void t_obstacle_brush_layer_window::move_adv_object(int index, int new_index)
{
	m_impl->move(index, new_index);
}

VA(0x00607440, 0x8)
void t_obstacle_brush_layer_window::OnChangeFillFactor()
{
	m_impl->on_change_fill_factor();
}

VA(0x00607450, 0x10)
void t_obstacle_brush_layer_window::remove_adv_object(int index)
{
	m_impl->remove(index);
}

VA(0x00607460, 0x63)
void t_obstacle_brush_layer_window::replace_adv_object(int index, std::auto_ptr<t_editor_adv_object> object)
{
	m_impl->replace(index, object);
}

VA(0x006074d0, 0x182)
void t_obstacle_brush_layer_window::write_drag_data(std::streambuf& stream) const
{
	stream << std::string(typeid(t_obstacle_paint_brush_layer).name());
	stream << GetCurrentProcessId();
	put(stream, &m_impl->m_layer);
}
