#include "precompiled.h"

#include "obstacle_brush_layer_window.h"

#include <limits.h>
#include <iterator>
#include <list>
#include <string>
#include <typeinfo>
#include <vector>

#include "abstract_bitmap.h"
#include "adv_object_menu.h"
#include "campaign_editor_strings.h"
#include "create_object_thumbnail.h"
#include "editor_adv_object.h"
#include "editor_ids.h"
#include "function_handler.h"
#include "object_thumbnail_cache.h"
#include "obstacle_paint_brush.h"
#include "prompt.h"
#include "replace_keywords.h"
#include "shared_ptr.h"

namespace
{
	using editor::k_palette_thumbnail_size;
	using editor::t_thumbnail_cache;

	t_screen_point const k_weight_size(60, 16);
}

// The thumbnails ask for their objects when they are made.
static void get_object(t_obstacle_paint_brush_layer_entry const& entry, t_editor_adv_object const*& object)
{
	object = entry.get_object();
}

// Adds to the menu of an obstacle what only this window has.
static void add_menu_items(dialogs::Menu& menu)
{
	editor::append_menu(menu, ID_CHANGE_WEIGHT, k_context_menu_weight_str);
}

class editor::t_obstacle_brush_layer_window::t_impl
{
public:
	t_impl(t_obstacle_brush_layer_window& window, t_obstacle_paint_brush_layer& layer);

	void draw(t_abstract_bitmap<u16>& dest, t_screen_point const& dest_point,
           t_abstract_bitmap<u16> const& source)
	{
		::draw(dest, dest_point, source, source.get_rect());
	}
	t_obstacle_paint_brush_layer& get_layer() const
	{
		return m_layer;
	}
	t_abstract_bitmap<u16> const& get_thumbnail(i32 index, bool is_selected);
	void                                     insert(i32 index, std::unique_ptr<t_editor_adv_object> object);
	void                                     move(i32 index, i32 new_index);
	void                                     on_change_weight();
	void                                     remove(i32 index);
	void                                     replace(i32 index, std::unique_ptr<t_editor_adv_object> object);

	typedef t_shared_ptr<t_abstract_bitmap<u16>> t_picture;

	t_obstacle_paint_brush_layer&  m_layer;
	t_obstacle_brush_layer_window& m_window;
	std::vector<t_thumbnail_cache> m_thumbnails;
	std::vector<t_thumbnail_cache> m_selected_thumbnails;
	// The thumbnails with the weights below them. A picture is null until it is shown.
	std::vector<t_picture> m_pictures;
	std::vector<t_picture> m_selected_pictures;
};

editor::t_obstacle_brush_layer_window::t_impl::t_impl(t_obstacle_brush_layer_window& window, t_obstacle_paint_brush_layer& layer)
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
                     false, k_palette_thumbnail_size));
		m_selected_thumbnails.push_back(
			t_thumbnail_cache(add_1st_argument<t_obstacle_paint_brush_layer_entry const&, t_editor_adv_object const*&>(
			                      function_2_handler(get_object), *entry),
                     true, k_palette_thumbnail_size));
	}
	m_pictures.resize(entries.size());
	m_selected_pictures.resize(entries.size());
}

t_abstract_bitmap<u16> const& editor::t_obstacle_brush_layer_window::t_impl::get_thumbnail(i32 index, bool is_selected)
{
	t_picture& picture = (is_selected ? m_selected_pictures : m_pictures)[index];

	if (picture.get() == nullptr)
	{
		static t_screen_point const k_picture_size(k_palette_thumbnail_size + t_screen_point(0, k_weight_size.y));

		picture = new t_memory_bitmap<u16>(k_picture_size.x, k_picture_size.y);

		std::vector<t_thumbnail_cache>&          thumbnails = is_selected ? m_selected_thumbnails : m_thumbnails;
		t_abstract_bitmap<u16> const& thumbnail = *thumbnails[index].get();

		draw(*picture, t_screen_point(0, 0), thumbnail);

		t_memory_bitmap<u16> image(k_weight_size.x, k_weight_size.y);

		fill(image, image.get_rect(), is_selected ? k_highlight_color : k_window_color);

		static t_screen_point const k_weight_pos(0, k_palette_thumbnail_size.y);

		draw(*picture, k_weight_pos, image);
	}
	return *picture;
}

void editor::t_obstacle_brush_layer_window::t_impl::insert(i32 index, std::unique_ptr<t_editor_adv_object> object)
{
	t_obstacle_paint_brush_layer::t_entry_list::iterator entry;

	entry = m_layer.add_entry(index, t_obstacle_paint_brush_layer_entry(std::move(object)));

	m_thumbnails.insert(
		m_thumbnails.begin() + index,
		t_thumbnail_cache(add_1st_argument<t_obstacle_paint_brush_layer_entry const&, t_editor_adv_object const*&>(
		                      function_2_handler(get_object), *entry),
                    false, k_palette_thumbnail_size));
	m_selected_thumbnails.insert(
		m_selected_thumbnails.begin() + index,
		t_thumbnail_cache(add_1st_argument<t_obstacle_paint_brush_layer_entry const&, t_editor_adv_object const*&>(
		                      function_2_handler(get_object), *entry),
                    true, k_palette_thumbnail_size));
	m_pictures.insert(m_pictures.begin() + index, t_picture());
	m_selected_pictures.insert(m_selected_pictures.begin() + index, t_picture());
	if (index <= m_window.get_selection())
		m_window.offset_selection(1);
	m_window.update_scroll_bar();
	m_window.redraw();
}

void editor::t_obstacle_brush_layer_window::t_impl::move(i32 index, i32 new_index)
{
	m_layer.move_entry(index, new_index);

	t_thumbnail_cache thumbnail = m_thumbnails[index];
	t_thumbnail_cache selected_thumbnail = m_selected_thumbnails[index];
	t_picture         picture = m_pictures[index];
	t_picture         selected_picture = m_selected_pictures[index];

	i32 i = index;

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

void editor::t_obstacle_brush_layer_window::t_impl::on_change_weight()
{
	i32 index = m_window.get_selection();

	if (index == k_no_selection)
		return;

	t_obstacle_paint_brush_layer_entry& entry = m_layer.get_entry(index);
	i32                                 weight = entry.get_weight();
	std::string title = replace_keywords(k_enter_weight_title, "%object", entry.get_object()->get_name());

	if (enter_number(weight, title, k_enter_weight_text, 1, INT_MAX) && weight != entry.get_weight())
	{
		entry.set_weight(weight);
		m_pictures[index] = nullptr;
		m_selected_pictures[index] = nullptr;
		m_window.redraw();
	}
}

void editor::t_obstacle_brush_layer_window::t_impl::remove(i32 index)
{
	m_layer.remove_entry(index);
	m_thumbnails.erase(m_thumbnails.begin() + index);
	m_selected_thumbnails.erase(m_selected_thumbnails.begin() + index);
	m_pictures.erase(m_pictures.begin() + index);
	m_selected_pictures.erase(m_selected_pictures.begin() + index);
	if (m_window.get_selection() == index)
		m_window.set_selection(k_no_selection);
	m_window.update_scroll_bar();
	m_window.redraw();
}

void editor::t_obstacle_brush_layer_window::t_impl::replace(i32 index, std::unique_ptr<t_editor_adv_object> object)
{
	t_obstacle_paint_brush_layer_entry& entry = m_layer.get_entry(index);

	entry.set_object(*object);
	m_thumbnails[index] =
		t_thumbnail_cache(add_1st_argument<t_obstacle_paint_brush_layer_entry const&, t_editor_adv_object const*&>(
		                      function_2_handler(get_object), entry),
                    false, k_palette_thumbnail_size);
	m_selected_thumbnails[index] =
		t_thumbnail_cache(add_1st_argument<t_obstacle_paint_brush_layer_entry const&, t_editor_adv_object const*&>(
		                      function_2_handler(get_object), entry),
                    true, k_palette_thumbnail_size);
	m_pictures[index] = nullptr;
	m_selected_pictures[index] = nullptr;
	m_window.redraw();
}

editor::t_obstacle_brush_layer_window::t_obstacle_brush_layer_window(t_obstacle_paint_brush_layer& layer)
	: t_adv_object_listing_window_base(dialogs::kFrame)
{
	set_moves_by_default(false);
	set_context_menu_handler(add_menu_items);
	m_impl.reset(new t_impl(*this, layer));
	show();
}

editor::t_obstacle_brush_layer_window::~t_obstacle_brush_layer_window()
{
}

t_editor_adv_object& editor::t_obstacle_brush_layer_window::get_adv_object(i32 index)
{
	return *m_impl->m_layer.get_entry(index).get_object();
}

t_editor_adv_object const& editor::t_obstacle_brush_layer_window::get_adv_object(i32 index) const
{
	return *m_impl->m_layer.get_entry(index).get_object();
}

t_screen_point editor::t_obstacle_brush_layer_window::get_image_size() const
{
	static t_screen_point const k_image_size = k_palette_thumbnail_size + t_screen_point(0, k_weight_size.y);

	return k_image_size;
}

i32 editor::t_obstacle_brush_layer_window::get_num_objects() const
{
	return m_impl->m_layer.get_entries().size();
}

t_abstract_bitmap<u16> const& editor::t_obstacle_brush_layer_window::get_thumbnail(i32 index, bool is_selected)
{
	return m_impl->get_thumbnail(index, is_selected);
}

void editor::t_obstacle_brush_layer_window::insert_adv_object(i32 index, std::unique_ptr<t_editor_adv_object> object)
{
	m_impl->insert(index, std::move(object));
}

// Retail bug: an object of the window with another layer counts as one of this window, because
// the comparison of the layer cannot make the result false any more.
bool editor::t_obstacle_brush_layer_window::is_own_drag_data(t_data_object const& data) const
{
	bool result = data.source_type != nullptr && *data.source_type == typeid(t_obstacle_paint_brush_layer);

	if (result && data.source == &m_impl->m_layer)
		result = true;
	return result;
}

void editor::t_obstacle_brush_layer_window::move_adv_object(i32 index, i32 new_index)
{
	m_impl->move(index, new_index);
}

void editor::t_obstacle_brush_layer_window::OnChangeWeight()
{
	m_impl->on_change_weight();
}

void editor::t_obstacle_brush_layer_window::on_command(i32 command)
{
	if (command == ID_CHANGE_WEIGHT)
		OnChangeWeight();
}

void editor::t_obstacle_brush_layer_window::remove_adv_object(i32 index)
{
	m_impl->remove(index);
}

void editor::t_obstacle_brush_layer_window::replace_adv_object(i32 index, std::unique_ptr<t_editor_adv_object> object)
{
	m_impl->replace(index, std::move(object));
}

void editor::t_obstacle_brush_layer_window::write_drag_data(t_data_object& data) const
{
	data.source_type = &typeid(t_obstacle_paint_brush_layer);
	data.source = &m_impl->m_layer;
}

void editor::t_obstacle_brush_layer_window::onPaint(dialogs::Drawing& drawing)
{
	t_adv_object_listing_window_base::onPaint(drawing);
	for (i32 index = 0; index < get_num_objects(); index++)
	{
		t_screen_rect rect = get_object_rect(index);

		if (rect.top < 0 || rect.top >= client().height)
			continue;
		// The frame and the margin are one pixel each.
		drawing.text({ rect.left + 2, rect.top + 2 + k_palette_thumbnail_size.y, k_weight_size.x, k_weight_size.y },
		             std::to_string(m_impl->get_layer().get_entry(index).get_weight()), 0xff000000);
	}
}
