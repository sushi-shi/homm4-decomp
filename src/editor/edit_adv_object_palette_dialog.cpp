#include "precompiled.h"

#include "edit_adv_object_palette_dialog.h"

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

#include "adv_actor_model_definition.h"
#include "adv_object_model.h"
#include "adv_object_model_cache.h"
#include "adv_object_palette.h"
#include "create_default_army.h"
#include "editor_adv_object.h"
#include "editor_adv_object_type_factory.h"
#include "editor_army.h"
#include "editor_layout.h"
#include "editor_stationary_adv_object.h"
#include "resource_directory.h"
#include "string_insensitive_compare.h"
#include "strip_resource_name.h"

namespace
{

// A model of the list.
struct t_model_entry
{
	t_model_entry(std::string const& name, i32 index)
		: m_name(name), m_resource_index(index)
	{
	}

	std::string m_name;
	i32         m_resource_index;
};

struct t_model_entry_less
{
	bool operator()(t_model_entry const& left, t_model_entry const& right) const
	{
		return string_insensitive_compare(left.m_name, right.m_name) < 0;
	}
};

// A new object that looks like the model.
std::unique_ptr<t_editor_adv_object> create_adv_object(i32 resource_index)
{
	std::string name = get_resource(resource_index)->m_name;
	std::string prefix;

	get_prefix(name).swap(prefix);
	strip_type_and_extension(name).swap(name);

	std::unique_ptr<t_editor_adv_object> object;

	if (string_insensitive_compare(prefix, t_resource_traits<t_adv_actor_model_definition>::prefix) == 0)
		object = create_default_army(name);
	else
	{
		t_resource_cache<t_adv_object_model> model_cache = get_adv_object_model_cache(name);
		t_cached_ptr<t_adv_object_model>     model = model_cache.get();

		object = create_editor_adv_object(model->get_qualified_type(), model_cache);
	}
	return object;
}

}

namespace editor
{

t_edit_adv_object_palette_dialog::t_edit_adv_object_palette_dialog(t_adv_object_palette& palette)
	: Dialog(IDD_EDIT_OBJECT_PALETTE), m_palette(palette)
{
	translate_dialog(*this);
	onClick(IDCLOSE, &t_edit_adv_object_palette_dialog::on_close_button_clicked);
	on(dialogs::Event::DragOut, IDC_ADV_OBJECT_MODELS, [this](i32 item, i32) {
		on_begin_drag(item);
		return true;
	});
	onDoubleClick(IDC_ADV_OBJECT_MODELS, &t_edit_adv_object_palette_dialog::on_model_double_clicked);
}

void t_edit_adv_object_palette_dialog::onInit()
{
	Dialog::onInit();
	m_window.reset(new t_canvas_panel<t_adv_object_palette_window>(m_palette, dialogs::kFrame | dialogs::kTabStop));

	auto& placeholder = control(IDC_PALETTE_PANE);

	m_window->create(*this);
	m_window->setRect(placeholder.rect());
	m_window->placeAfter(placeholder);
	placeholder.remove();
	m_window->onSize();
	m_window->show();

	std::string                actor_prefix = t_resource_traits<t_adv_actor_model_definition>::prefix;
	std::string                object_prefix = t_resource_traits<t_adv_object_model_24>::prefix;
	std::vector<t_model_entry> models;
	i32                        count = get_resource_count();

	for (i32 i = 0; i < count; i++)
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

	auto& model_list = get<dialogs::Table>(IDC_ADV_OBJECT_MODELS);

	model_list.addColumn("", model_list.innerWidth());

	std::vector<t_model_entry>::iterator end = models.end();

	for (std::vector<t_model_entry>::iterator model = models.begin(); model != end; ++model)
		model_list.insert(model_list.count(), model->m_name, model->m_resource_index);
}

void t_edit_adv_object_palette_dialog::on_close_button_clicked()
{
	close(IDCLOSE);
}

void t_edit_adv_object_palette_dialog::on_begin_drag(i32 item)
{
	std::unique_ptr<t_editor_adv_object> object = create_adv_object(
		static_cast<i32>(get<dialogs::Table>(IDC_ADV_OBJECT_MODELS).rowData(item)));

	if (object != nullptr)
	{
		t_data_object source;

		source.object = std::move(object);
		// The list has no canvas, so that of the palette captures the pointer.
		get_window().begin_drag(std::move(source), k_drop_effect_copy);
	}
}

void t_edit_adv_object_palette_dialog::on_model_double_clicked()
{
	auto& model_list = get<dialogs::Table>(IDC_ADV_OBJECT_MODELS);
	i32   item = model_list.selected();

	if (item >= 0)
	{
		std::unique_ptr<t_editor_adv_object> object = create_adv_object(static_cast<i32>(model_list.rowData(item)));

		if (object != nullptr)
		{
			i32 index = m_palette.get_object_count();

			m_palette.add(std::move(object));
			get_window().select_object(index);
		}
	}
}

}
