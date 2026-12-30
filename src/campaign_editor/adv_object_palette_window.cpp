#include "stdafx.h"

#include "adv_object_palette_window.h"

#include <map>
#include <memory>
#include <streambuf>
#include <string>
#include <typeinfo>
#include <utility>
#include <vector>

#include "adv_object_palette.h"
#include "editor_adv_object.h"
#include "function_handler.h"
#include "object_thumbnail_cache.h"
#include "shared_ptr.h"
#include "streambuf_operators.h"
#include "vector_set.h"

namespace
{

typedef t_adv_object_palette_window::t_impl t_window_impl;

// The thumbnails ask for their objects when they are made.
VA(0x00433120, 0xc)
void get_object(t_adv_object_palette::t_object_node& node, t_editor_adv_object const*& object)
{
	object = &node.get_object();
}

VA(0x00433130, 0x2f)
t_handler_1<t_editor_adv_object const*&> object_getter(t_adv_object_palette::t_object_node& node)
{
	return add_1st_argument<t_adv_object_palette::t_object_node&, t_editor_adv_object const*&>(
		function_2_handler(get_object), node);
}

// The two pictures of an object.
struct t_thumbnails
{
	t_thumbnails(t_adv_object_palette::t_object_node& node)
		: m_normal(object_getter(node), false, k_palette_thumbnail_size),
		  m_selected(object_getter(node), true, k_palette_thumbnail_size)
	{
	}

	t_thumbnail_cache m_normal;
	t_thumbnail_cache m_selected;
}; // SIZE(t_thumbnails, 0x10)

// What all windows with one palette share: the thumbnails of its objects.
class t_view_info : private t_adv_object_palette_viewer
{
public:
	typedef t_vector_set<t_window_impl*> t_window_set;

	t_view_info(t_adv_object_palette& palette);
	~t_view_info();

	t_cached_ptr<t_abstract_bitmap<unsigned short> > get_thumbnail(int index)
	{
		return m_thumbnails[index].m_normal.get();
	}
	t_cached_ptr<t_abstract_bitmap<unsigned short> > get_selected_thumbnail(int index)
	{
		return m_thumbnails[index].m_selected.get();
	}

	// Chosen for the match, not proven: report the first window, just as
	// remove_window reports the last. The constructor ignores the result.
	//
	// Evidence: 0x433c00 calls lower_bound and vector::insert. Returning void
	// expands the insert. Returning the comparison directly changes the calls too.
	bool add_window(t_window_impl* window)
	{
		m_windows.insert(window);
		if (m_windows.size() == 1)
			return true;
		return false;
	}
	// Whether it was the last window.
	bool remove_window(t_window_impl* window)
	{
		m_windows.erase(window);
		return m_windows.empty();
	}

	virtual void on_adv_object_inserted(t_adv_object_palette& palette, int index);
	virtual void on_adv_object_moved(t_adv_object_palette& palette, int old_index, int new_index);
	virtual void on_adv_object_removed(t_adv_object_palette& palette, t_editor_adv_object& object);
	virtual void on_adv_object_replaced(t_adv_object_palette& palette, int index);
	virtual void on_cleared(t_adv_object_palette& palette);
	virtual void on_clearing(t_adv_object_palette& palette);
	virtual void on_removing_adv_object(t_adv_object_palette& palette, int index);
	virtual void on_replacing_adv_object(t_adv_object_palette& palette, int index);

	t_adv_object_palette&     m_palette;
	t_window_set              m_windows;
	std::vector<t_thumbnails> m_thumbnails;
}; // SIZE(t_view_info, 0x28)

typedef std::map<t_adv_object_palette*, t_shared_ptr<t_view_info> > t_view_info_map;

// The palettes that windows show now. The map lives as long as there is a window.
int              g_window_count = 0;
t_view_info_map* g_view_infos = NULL;

}

class t_adv_object_palette_window::t_impl
{
public:
	t_impl(t_adv_object_palette_window& window, t_adv_object_palette& palette)
		: m_window(window), m_palette(palette)
	{
	}

	void on_adv_object_inserted(t_view_info& info, int index)
	{
		if (index <= m_window.get_selection())
			m_window.offset_selection(1);
		update();
	}
	void on_adv_object_moved(t_view_info& info, int old_index, int new_index);
	void on_adv_object_removed(t_view_info& info)
	{
		update();
	}
	void on_adv_object_replaced(t_view_info& info, int index)
	{
		update();
	}
	void on_cleared(t_view_info& info)
	{
		update();
	}
	void on_clearing(t_view_info& info)
	{
		m_window.set_selection(k_no_selection);
	}
	void on_removing_adv_object(t_view_info& info, int index)
	{
		if (m_window.get_selection() == index)
			m_window.set_selection(k_no_selection);
		else if (m_window.get_selection() > index)
			m_window.offset_selection(-1);
	}
	void on_replacing_adv_object(t_view_info& info, int index)
	{
	}
	void update()
	{
		m_window.update_scroll_bar();
		m_window.redraw();
		m_window.update_tool_tips();
	}

	t_adv_object_palette_window& m_window;
	t_adv_object_palette&        m_palette;
	t_view_info_map::iterator    m_view_info;
}; // SIZE(t_adv_object_palette_window::t_impl, 0xc)

namespace
{

VA(0x00433160, 0x20c)
t_view_info::t_view_info(t_adv_object_palette& palette)
	: m_palette(palette)
{
	m_palette.add_viewer(this);
	try
	{
		int count = m_palette.get_object_count();

		m_thumbnails.reserve(count);
		for (int i = 0; i < count; i++)
			m_thumbnails.push_back(t_thumbnails(m_palette.get_object_node(i)));
	}
	catch (...)
	{
		m_palette.remove_viewer(this);
		throw;
	}
}

VA(0x00433400, 0xb4)
t_view_info::~t_view_info()
{
	m_palette.remove_viewer(this);
}

VA(0x004334c0, 0x131)
void t_view_info::on_adv_object_inserted(t_adv_object_palette& palette, int index)
{
	m_thumbnails.insert(m_thumbnails.begin() + index, t_thumbnails(m_palette.get_object_node(index)));

	t_window_set::const_iterator end = m_windows.end();

	for (t_window_set::const_iterator window = m_windows.begin(); window != end; ++window)
		(*window)->on_adv_object_inserted(*this, index);
}

VA(0x00433600, 0x17f)
void t_view_info::on_adv_object_moved(t_adv_object_palette& palette, int old_index, int new_index)
{
	t_thumbnails thumbnails = m_thumbnails[old_index];
	int          i;

	if (old_index < new_index)
	{
		for (i = old_index; i < new_index; i++)
			m_thumbnails[i] = m_thumbnails[i + 1];
	}
	else
	{
		for (i = old_index; i > new_index; i--)
			m_thumbnails[i] = m_thumbnails[i - 1];
	}
	m_thumbnails[new_index] = thumbnails;

	t_window_set::const_iterator end = m_windows.end();

	for (t_window_set::const_iterator window = m_windows.begin(); window != end; ++window)
		(*window)->on_adv_object_moved(*this, old_index, new_index);
}

VA(0x00433810, 0x31)
void t_view_info::on_adv_object_removed(t_adv_object_palette& palette, t_editor_adv_object& object)
{
	t_window_set::const_iterator end = m_windows.end();

	for (t_window_set::const_iterator window = m_windows.begin(); window != end; ++window)
		(*window)->on_adv_object_removed(*this);
}

VA(0x00433850, 0x12e)
void t_view_info::on_adv_object_replaced(t_adv_object_palette& palette, int index)
{
	m_thumbnails[index] = t_thumbnails(m_palette.get_object_node(index));

	t_window_set::const_iterator end = m_windows.end();

	for (t_window_set::const_iterator window = m_windows.begin(); window != end; ++window)
		(*window)->on_adv_object_replaced(*this, index);
}

VA(0x00433980, 0x31)
void t_view_info::on_cleared(t_adv_object_palette& palette)
{
	t_window_set::const_iterator end = m_windows.end();

	for (t_window_set::const_iterator window = m_windows.begin(); window != end; ++window)
		(*window)->on_cleared(*this);
}

VA(0x004339c0, 0x8d)
void t_view_info::on_clearing(t_adv_object_palette& palette)
{
	t_window_set::const_iterator end = m_windows.end();

	for (t_window_set::const_iterator window = m_windows.begin(); window != end; ++window)
		(*window)->on_clearing(*this);
	m_thumbnails.clear();
}

VA(0x00433a60, 0xe8)
void t_view_info::on_removing_adv_object(t_adv_object_palette& palette, int index)
{
	t_window_set::const_iterator end = m_windows.end();

	for (t_window_set::const_iterator window = m_windows.begin(); window != end; ++window)
		(*window)->on_removing_adv_object(*this, index);
	m_thumbnails.erase(m_thumbnails.begin() + index);
}

VA(0x00433b50, 0x13)
void t_view_info::on_replacing_adv_object(t_adv_object_palette& palette, int index)
{
	t_window_set::const_iterator end = m_windows.end();

	for (t_window_set::const_iterator window = m_windows.begin(); window != end; ++window)
		(*window)->on_replacing_adv_object(*this, index);
}

}

VA(0x00433b70, 0x8b)
void t_adv_object_palette_window::t_impl::on_adv_object_moved(t_view_info& info, int old_index, int new_index)
{
	if (m_window.get_selection() == old_index)
		m_window.set_selection(new_index);
	else if (new_index > old_index)
	{
		if (m_window.get_selection() > old_index && m_window.get_selection() <= new_index)
			m_window.offset_selection(-1);
	}
	else if (m_window.get_selection() < old_index && m_window.get_selection() >= new_index)
		m_window.offset_selection(1);
	m_window.redraw();
}

VA(0x00433c00, 0x284)
t_adv_object_palette_window::t_adv_object_palette_window(CWnd* parent, t_adv_object_palette& palette)
	: t_adv_object_listing_window_base(parent, palette.get_name().c_str())
{
	m_impl.reset(new t_impl(*this, palette));

	t_impl& impl = *m_impl;

	if (g_window_count++ == 0)
		g_view_infos = new t_view_info_map;
	impl.m_view_info = g_view_infos->find(&impl.m_palette);
	if (impl.m_view_info == g_view_infos->end())
	{
		t_shared_ptr<t_view_info> info(new t_view_info(impl.m_palette));

		impl.m_view_info = g_view_infos->insert(std::make_pair(&palette, info)).first;
	}
	impl.m_view_info->second->add_window(m_impl.get());
}

VA(0x00434070, 0x14f)
t_adv_object_palette_window::~t_adv_object_palette_window()
{
	t_impl& impl = *m_impl;

	if (impl.m_view_info->second->remove_window(m_impl.get()))
		g_view_infos->erase(impl.m_view_info);
	if (--g_window_count == 0)
	{
		delete g_view_infos;
		g_view_infos = NULL;
	}
}

// Retail bug: an object of the window with another palette counts as one of this window, because
// the comparisons of the process and the palette cannot make the result false any more.
VA(0x004341c0, 0x17d)
bool t_adv_object_palette_window::is_own_drag_data(std::streambuf& stream) const
{
	t_impl const& impl = *m_impl;
	bool          result = false;

	try
	{
		std::string name;

		stream >> name;
		result = name == typeid(t_adv_object_palette).name();
	}
	catch (t_streambuf_read_failure const&)
	{
	}
	if (result)
	{
		try
		{
			if (get<DWORD>(stream) == GetCurrentProcessId()
			    && get<t_adv_object_palette const*>(stream) == &impl.m_palette)
				result = true;
		}
		catch (t_streambuf_read_failure const&)
		{
		}
	}
	return result;
}

VA(0x00434340, 0x181)
void t_adv_object_palette_window::write_drag_data(std::streambuf& stream) const
{
	t_impl const& impl = *m_impl;

	stream << std::string(typeid(t_adv_object_palette).name());
	stream << GetCurrentProcessId();
	put(stream, &impl.m_palette);
}

VA(0x004344d0, 0x13)
t_editor_adv_object& t_adv_object_palette_window::get_adv_object(int index)
{
	return m_impl->m_palette.get_object(index);
}

t_editor_adv_object const& t_adv_object_palette_window::get_adv_object(int index) const
{
	return m_impl->m_palette.get_object(index);
}

VA(0x004344f0, 0x18)
t_screen_point t_adv_object_palette_window::get_image_size() const
{
	return k_palette_thumbnail_size;
}

VA(0x00434510, 0xb)
int t_adv_object_palette_window::get_num_objects() const
{
	return m_impl->m_palette.get_object_count();
}

VA(0x00434520, 0xff)
t_abstract_bitmap<unsigned short> const& t_adv_object_palette_window::get_thumbnail(int index, bool is_selected)
{
	t_view_info& info = *m_impl->m_view_info->second;

	if (is_selected)
		return *info.get_selected_thumbnail(index);
	return *info.get_thumbnail(index);
}

VA(0x00434680, 0x64)
void t_adv_object_palette_window::insert_adv_object(int index, std::auto_ptr<t_editor_adv_object> object)
{
	m_impl->m_palette.insert(index, object);
}

VA(0x004346f0, 0x18)
void t_adv_object_palette_window::move_adv_object(int index, int new_index)
{
	m_impl->m_palette.move(index, new_index);
}

VA(0x00434710, 0x40)
void t_adv_object_palette_window::remove_adv_object(int index)
{
	m_impl->m_palette.remove(index);
}

VA(0x00434750, 0x8d)
void t_adv_object_palette_window::replace_adv_object(int index, std::auto_ptr<t_editor_adv_object> object)
{
	m_impl->m_palette.replace(index, object);
}
