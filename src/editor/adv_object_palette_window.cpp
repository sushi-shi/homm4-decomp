#include "precompiled.h"

#include "adv_object_palette_window.h"

#include <map>
#include <memory>
#include <typeinfo>
#include <utility>
#include <vector>

#include "adv_object_palette.h"
#include "editor_adv_object.h"
#include "function_handler.h"
#include "object_thumbnail_cache.h"
#include "shared_ptr.h"
#include "vector_set.h"

namespace
{

using editor::t_thumbnail_cache;

typedef editor::t_adv_object_palette_window::t_impl t_window_impl;

// The thumbnails ask for their objects when they are made.
void get_object(t_adv_object_palette::t_object_node& node, t_editor_adv_object const*& object)
{
	object = &node.get_object();
}

t_handler_1<t_editor_adv_object const*&> object_getter(t_adv_object_palette::t_object_node& node)
{
	return add_1st_argument<t_adv_object_palette::t_object_node&, t_editor_adv_object const*&>(
		function_2_handler(get_object), node);
}

// The two pictures of an object.
struct t_thumbnails
{
	t_thumbnails(t_adv_object_palette::t_object_node& node)
		: m_normal(object_getter(node), false, editor::k_palette_thumbnail_size),
		  m_selected(object_getter(node), true, editor::k_palette_thumbnail_size)
	{
	}

	t_thumbnail_cache m_normal;
	t_thumbnail_cache m_selected;
};

// What all windows with one palette share: the thumbnails of its objects.
class t_view_info : private t_adv_object_palette_viewer
{
public:
	typedef t_vector_set<t_window_impl*> t_window_set;

	t_view_info(t_adv_object_palette& palette);
	~t_view_info();

	t_cached_ptr<t_abstract_bitmap<u16>> get_thumbnail(i32 index)
	{
		return m_thumbnails[index].m_normal.get();
	}
	t_cached_ptr<t_abstract_bitmap<u16>> get_selected_thumbnail(i32 index)
	{
		return m_thumbnails[index].m_selected.get();
	}

	// Ours, not proven: report the first window, just as remove_window reports the last.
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

	virtual void on_adv_object_inserted(t_adv_object_palette& palette, i32 index);
	virtual void on_adv_object_moved(t_adv_object_palette& palette, i32 old_index, i32 new_index);
	virtual void on_adv_object_removed(t_adv_object_palette& palette, t_editor_adv_object& object);
	virtual void on_adv_object_replaced(t_adv_object_palette& palette, i32 index);
	virtual void on_cleared(t_adv_object_palette& palette);
	virtual void on_clearing(t_adv_object_palette& palette);
	virtual void on_removing_adv_object(t_adv_object_palette& palette, i32 index);
	virtual void on_replacing_adv_object(t_adv_object_palette& palette, i32 index);

	t_adv_object_palette&     m_palette;
	t_window_set              m_windows;
	std::vector<t_thumbnails> m_thumbnails;
};

typedef std::map<t_adv_object_palette*, t_shared_ptr<t_view_info>> t_view_info_map;

// The palettes that windows show now. The map lives as long as there is a window.
i32              g_window_count = 0;
t_view_info_map* g_view_infos = nullptr;

}

class editor::t_adv_object_palette_window::t_impl
{
public:
	t_impl(t_adv_object_palette_window& window, t_adv_object_palette& palette)
		: m_window(window), m_palette(palette)
	{
	}

	void on_adv_object_inserted(t_view_info&, i32 index)
	{
		if (index <= m_window.get_selection())
			m_window.offset_selection(1);
		update();
	}
	void on_adv_object_moved(t_view_info& info, i32 old_index, i32 new_index);
	void on_adv_object_removed(t_view_info&)
	{
		update();
	}
	void on_adv_object_replaced(t_view_info&, i32)
	{
		update();
	}
	void on_cleared(t_view_info&)
	{
		update();
	}
	void on_clearing(t_view_info&)
	{
		m_window.set_selection(k_no_selection);
	}
	void on_removing_adv_object(t_view_info&, i32 index)
	{
		if (m_window.get_selection() == index)
			m_window.set_selection(k_no_selection);
		else if (m_window.get_selection() > index)
			m_window.offset_selection(-1);
	}
	void on_replacing_adv_object(t_view_info&, i32)
	{
	}
	void update()
	{
		m_window.update_scroll_bar();
		m_window.redraw();
	}

	t_adv_object_palette_window& m_window;
	t_adv_object_palette&        m_palette;
	t_view_info_map::iterator    m_view_info;
};

namespace
{

t_view_info::t_view_info(t_adv_object_palette& palette)
	: m_palette(palette)
{
	m_palette.add_viewer(this);
	try
	{
		i32 count = m_palette.get_object_count();

		m_thumbnails.reserve(count);
		for (i32 i = 0; i < count; i++)
			m_thumbnails.push_back(t_thumbnails(m_palette.get_object_node(i)));
	}
	catch (...)
	{
		m_palette.remove_viewer(this);
		throw;
	}
}

t_view_info::~t_view_info()
{
	m_palette.remove_viewer(this);
}

void t_view_info::on_adv_object_inserted(t_adv_object_palette&, i32 index)
{
	m_thumbnails.insert(m_thumbnails.begin() + index, t_thumbnails(m_palette.get_object_node(index)));

	t_window_set::const_iterator end = m_windows.end();

	for (t_window_set::const_iterator window = m_windows.begin(); window != end; ++window)
		(*window)->on_adv_object_inserted(*this, index);
}

void t_view_info::on_adv_object_moved(t_adv_object_palette&, i32 old_index, i32 new_index)
{
	t_thumbnails thumbnails = m_thumbnails[old_index];
	i32          i;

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

void t_view_info::on_adv_object_removed(t_adv_object_palette&, t_editor_adv_object&)
{
	t_window_set::const_iterator end = m_windows.end();

	for (t_window_set::const_iterator window = m_windows.begin(); window != end; ++window)
		(*window)->on_adv_object_removed(*this);
}

void t_view_info::on_adv_object_replaced(t_adv_object_palette&, i32 index)
{
	m_thumbnails[index] = t_thumbnails(m_palette.get_object_node(index));

	t_window_set::const_iterator end = m_windows.end();

	for (t_window_set::const_iterator window = m_windows.begin(); window != end; ++window)
		(*window)->on_adv_object_replaced(*this, index);
}

void t_view_info::on_cleared(t_adv_object_palette&)
{
	t_window_set::const_iterator end = m_windows.end();

	for (t_window_set::const_iterator window = m_windows.begin(); window != end; ++window)
		(*window)->on_cleared(*this);
}

void t_view_info::on_clearing(t_adv_object_palette&)
{
	t_window_set::const_iterator end = m_windows.end();

	for (t_window_set::const_iterator window = m_windows.begin(); window != end; ++window)
		(*window)->on_clearing(*this);
	m_thumbnails.clear();
}

void t_view_info::on_removing_adv_object(t_adv_object_palette&, i32 index)
{
	t_window_set::const_iterator end = m_windows.end();

	for (t_window_set::const_iterator window = m_windows.begin(); window != end; ++window)
		(*window)->on_removing_adv_object(*this, index);
	m_thumbnails.erase(m_thumbnails.begin() + index);
}

void t_view_info::on_replacing_adv_object(t_adv_object_palette&, i32 index)
{
	t_window_set::const_iterator end = m_windows.end();

	for (t_window_set::const_iterator window = m_windows.begin(); window != end; ++window)
		(*window)->on_replacing_adv_object(*this, index);
}

}

void editor::t_adv_object_palette_window::t_impl::on_adv_object_moved(t_view_info&, i32 old_index, i32 new_index)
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

editor::t_adv_object_palette_window::t_adv_object_palette_window(t_adv_object_palette& palette, u32 style)
	: t_adv_object_listing_window_base(style)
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

editor::t_adv_object_palette_window::~t_adv_object_palette_window()
{
	t_impl& impl = *m_impl;

	if (impl.m_view_info->second->remove_window(m_impl.get()))
		g_view_infos->erase(impl.m_view_info);
	if (--g_window_count == 0)
	{
		delete g_view_infos;
		g_view_infos = nullptr;
	}
}

// Retail bug: an object of the window with another palette counts as one of this window, because
// the comparison of the palette cannot make the result false any more.
bool editor::t_adv_object_palette_window::is_own_drag_data(t_data_object const& data) const
{
	t_impl const& impl = *m_impl;
	bool          result = data.source_type != nullptr && *data.source_type == typeid(t_adv_object_palette);

	if (result)
	{
		if (data.source == &impl.m_palette)
			result = true;
	}
	return result;
}

void editor::t_adv_object_palette_window::write_drag_data(t_data_object& data) const
{
	t_impl const& impl = *m_impl;

	data.source_type = &typeid(t_adv_object_palette);
	data.source = &impl.m_palette;
}

t_editor_adv_object& editor::t_adv_object_palette_window::get_adv_object(i32 index)
{
	return m_impl->m_palette.get_object(index);
}

t_editor_adv_object const& editor::t_adv_object_palette_window::get_adv_object(i32 index) const
{
	return m_impl->m_palette.get_object(index);
}

t_screen_point editor::t_adv_object_palette_window::get_image_size() const
{
	return k_palette_thumbnail_size;
}

i32 editor::t_adv_object_palette_window::get_num_objects() const
{
	return m_impl->m_palette.get_object_count();
}

t_abstract_bitmap<u16> const& editor::t_adv_object_palette_window::get_thumbnail(i32 index, bool is_selected)
{
	t_view_info& info = *m_impl->m_view_info->second;

	if (is_selected)
		return *info.get_selected_thumbnail(index);
	return *info.get_thumbnail(index);
}

void editor::t_adv_object_palette_window::insert_adv_object(i32 index, std::unique_ptr<t_editor_adv_object> object)
{
	m_impl->m_palette.insert(index, std::move(object));
}

void editor::t_adv_object_palette_window::move_adv_object(i32 index, i32 new_index)
{
	m_impl->m_palette.move(index, new_index);
}

void editor::t_adv_object_palette_window::remove_adv_object(i32 index)
{
	m_impl->m_palette.remove(index);
}

void editor::t_adv_object_palette_window::replace_adv_object(i32 index, std::unique_ptr<t_editor_adv_object> object)
{
	m_impl->m_palette.replace(index, std::move(object));
}
