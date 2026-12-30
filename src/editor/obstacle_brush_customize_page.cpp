#include "precompiled.h"

#include "obstacle_brush_customize_page.h"

#include <fstream>
#include <istream>
#include <iterator>
#include <ostream>
#include <stdexcept>
#include <string.h>

#include "adv_object_palette_metagroup.h"
#include "campaign_editor_strings.h"
#include "compressed_filter.h"
#include "dialogs/FileDialog.h"
#include "editor_adv_object.h"
#include "editor_adv_object_io.h"
#include "editor_layout.h"
#include "external_string.h"
#include "obstacle_brush_properties_dialog.h"
#include "pending_file.h"
#include "platform/file.h"
#include "prompt_for_file_name.h"
#include "replace_keywords.h"
#include "streambuf_operators.h"
#include "string_import_export.h"
#include "text_tag.h"

namespace
{

using namespace dialogs;

char const k_current_obstacle_brush_file_name[] = "Data/current.pbg";
char const k_default_obstacle_brush_file_name[] = "Data/default.pbg";

std::string const k_text_file_extension = "txt";
std::string const k_brush_file_extension = "h4b";

// A file with one brush.
char const           k_brush_file_signature[] = "H4BRUSH";
u16 const k_brush_file_version = 0;

// The texts of all brushes.
char const k_brush_text_file_name[] = "brush_test.txt";
char const k_brush_list_tag[] = "obstacle_brush_list";
char const k_end_brush_list_tag[] = "end_obstacle_brush_list";
char const k_brush_tag[] = "obstacle_brush";
char const k_brush_description_tag[] = "obstacle_brush_description";

// The words of MFC.
char const k_failed_to_open_doc[] = "Failed to open document.";
char const k_failed_to_save_doc[] = "Failed to save document.";

} // namespace

namespace editor
{

t_obstacle_brush_customize_page::t_obstacle_brush_customize_page(t_adv_object_palette_metagroup& metagroup)
	: Page(IDD_OBSTACLE_BRUSH_CUSTOMIZE_PAGE), m_metagroup(metagroup), m_brushes(g_obstacle_paint_brushes)
{
	m_modified = false;
	translate_dialog(*this);
	onClick(IDC_RESET_OBSTACLE_BRUSHES, &t_obstacle_brush_customize_page::on_reset_button_clicked);
	onSelect(IDC_OBSTACLE_BRUSHES, &t_obstacle_brush_customize_page::on_brush_selected);
	onClick(IDC_CHANGE_OBSTACLE_BRUSH, &t_obstacle_brush_customize_page::on_change_button_clicked);
	onClick(IDC_ADD_OBSTACLE_BRUSH, &t_obstacle_brush_customize_page::on_add_button_clicked);
	onClick(IDC_COPY_OBSTACLE_BRUSH, &t_obstacle_brush_customize_page::on_copy_button_clicked);
	onClick(IDC_DELETE_OBSTACLE_BRUSH, &t_obstacle_brush_customize_page::on_delete_button_clicked);
	onClick(IDC_EXPORT_OBSTACLE_BRUSH, &t_obstacle_brush_customize_page::on_export_brush_clicked);
	onClick(IDC_IMPORT_OBSTACLE_BRUSH, &t_obstacle_brush_customize_page::on_import_brush_clicked);
	onClick(IDC_EXPORT_OBSTACLE_BRUSH_TEXT, &t_obstacle_brush_customize_page::on_export_brush_text_clicked);
	onClick(IDC_IMPORT_OBSTACLE_BRUSH_TEXT, &t_obstacle_brush_customize_page::on_import_brush_text_clicked);
	onDoubleClick(IDC_OBSTACLE_BRUSHES, &t_obstacle_brush_customize_page::on_change_button_clicked);
}

void t_obstacle_brush_customize_page::onInit()
{
	Page::onInit();
	fill_brush_list();
	update_buttons();
}

void t_obstacle_brush_customize_page::onOK()
{
	if (m_modified)
	{
		g_obstacle_paint_brushes.swap(m_brushes);

		try
		{
			write_player_file(k_current_obstacle_brush_file_name, [](std::filebuf& file) {
				t_deflate_filter filter(file);

				return g_obstacle_paint_brushes.write(filter) && filter.close() != -1;
			});
		}
		catch (std::exception&)
		{
			messageBox(k_error_saving_obstacle_brushes, text(), Buttons::OK, Sign::Error);
		}
	}
}

void t_obstacle_brush_customize_page::on_reset_button_clicked()
{
	if (messageBox(k_reset_brush_confirm, text(), Buttons::YesNo, Sign::Warning) != IDYES)
		return;
	try
	{
		std::filebuf file;

		if (file.open(platform::file_to_read(k_default_obstacle_brush_file_name), std::ios::in | std::ios::binary) != nullptr)
		{
			{
				t_inflate_filter             filter(file);
				t_adv_object_type_change_set change_set;

				if (!m_brushes.read(filter, k_adv_object_source_brush, change_set))
					throw t_streambuf_read_failure();
			}
			m_modified = true;
			fill_brush_list();
			update_buttons();
		}
		else
			throw t_streambuf_read_failure();
	}
	catch (std::exception const&)
	{
		messageBox(k_error_rereading_default_obstacle_brushes, text(), Buttons::OK, Sign::Error);
	}
}

void t_obstacle_brush_customize_page::on_change_button_clicked()
{
	edit_brush();
}

void t_obstacle_brush_customize_page::on_brush_selected()
{
	update_buttons();
}

void t_obstacle_brush_customize_page::on_add_button_clicked()
{
	t_obstacle_paint_brush             brush;
	t_obstacle_brush_properties_dialog dialog(brush, m_metagroup);

	if (dialog.run() == IDOK)
	{
		m_brushes.push_back(brush);
		m_modified = true;
		fill_brush_list();
		brush_list().select(brush_list().count() - 1);
		update_buttons();
	}
}

void t_obstacle_brush_customize_page::on_copy_button_clicked()
{
	i32 index = brush_list().selected();

	if (index >= 0)
	{
		t_obstacle_paint_brush_list::iterator position = m_brushes.begin();

		std::advance(position, index);

		t_obstacle_paint_brush brush = *position;

		brush.set_name(replace_keywords(k_copied_obstacle_brush_name, "%original_name", brush.get_name()));
		m_brushes.push_back(brush);
		m_modified = true;
		fill_brush_list();
		brush_list().select(brush_list().count() - 1);
		update_buttons();
	}
}

void t_obstacle_brush_customize_page::on_delete_button_clicked()
{
	i32 index = brush_list().selected();

	if (index >= 0)
	{
		t_obstacle_paint_brush_list::iterator position = m_brushes.begin();

		std::advance(position, index);

		std::string message =
		    replace_keywords(k_delete_obstacle_brush_confirm, "%brush_name", position->get_name());

		if (messageBox(message, text(), Buttons::YesNo, Sign::Warning) != IDYES)
			return;
		m_brushes.erase(position);
		m_modified = true;
		fill_brush_list();
		if (index >= brush_list().count())
			index = brush_list().count() - 1;
		brush_list().select(index);
		update_buttons();
	}
}

void t_obstacle_brush_customize_page::on_export_brush_clicked()
{
	i32 index = brush_list().selected();

	if (index < 0)
		return;

	t_obstacle_paint_brush_list::iterator position = m_brushes.begin();

	std::advance(position, index);

	t_obstacle_paint_brush const& brush = *position;
	std::string                   default_name = brush.get_name() + "." + k_brush_file_extension;
	std::string                   path;

	if (!prompt_for_file_name(default_name, k_export_brush_filter_name, "." + k_brush_file_extension, false, path))
		return;

	try
	{
		write_file(path, [&](std::filebuf& file) {
			t_deflate_filter filter(file);

			if (!write(filter, k_brush_file_signature, sizeof(k_brush_file_signature)))
				throw t_streambuf_write_failure();
			put<u16>(filter, k_brush_file_version);
			put<u16>(filter, t_obstacle_paint_brush::get_version());
			put<u16>(filter, t_obstacle_paint_brush_layer::get_version());
			put<u16>(filter, t_obstacle_paint_brush_layer_entry::get_version());
			put<i32>(filter, k_adv_object_version);
			if (!brush.write(filter))
				throw t_streambuf_write_failure();
			return filter.close() != -1;
		});
		fileWritten(path);
	}
	catch (std::exception const&)
	{
		messageBox(k_failed_to_save_doc, text(), Buttons::OK, Sign::Error);
		return;
	}
}

void t_obstacle_brush_customize_page::on_import_brush_clicked()
{
	t_obstacle_paint_brush brush;
	std::string            default_name = "";
	std::string            path;

	if (!prompt_for_file_name(default_name, k_export_brush_filter_name, "." + k_brush_file_extension, true, path))
		return;

	try
	{
		std::filebuf file;

		if (file.open(path, std::ios::in | std::ios::binary) == nullptr)
			throw t_streambuf_read_failure();

		t_inflate_filter  filter(file);
		char              signature[sizeof(k_brush_file_signature)];

		if (!read(filter, signature, sizeof(signature)))
			throw t_streambuf_read_failure();
		if (memcmp(signature, k_brush_file_signature, sizeof(signature)) != 0)
			throw t_streambuf_read_failure();
		if (::get<u16>(filter) > k_brush_file_version)
			throw t_streambuf_read_failure();

		u16               brush_version = ::get<u16>(filter);
		u16               brush_layer_version = ::get<u16>(filter);
		u16               brush_layer_entry_version = ::get<u16>(filter);
		i32                          object_version = ::get<i32>(filter);
		t_adv_object_type_change_set change_set;

		if (!brush.read(filter, brush_version, brush_layer_version, brush_layer_entry_version, object_version,
                  k_adv_object_source_brush_import, change_set))
			throw t_streambuf_read_failure();
	}
	catch (std::exception const&)
	{
		messageBox(k_failed_to_open_doc, text(), Buttons::OK, Sign::Error);
		return;
	}

	t_obstacle_paint_brush_list::iterator position = m_brushes.begin();

	for (; position != m_brushes.end(); ++position)
	{
		if (position->get_name() == brush.get_name())
		{
			std::string message =
			    replace_keywords(k_obstacle_brush_overwrite_existing, "%brush_name", brush.get_name());
			i32 answer = messageBox(message, text(), Buttons::YesNoCancel, Sign::Question);

			if (answer == IDNO)
				position = m_brushes.end();
			else if (answer != IDYES)
				return;
			break;
		}
	}
	if (position != m_brushes.end())
		*position = brush;
	else
	{
		t_obstacle_paint_brush_list::iterator last;

		m_brushes.push_back(brush);
		last = m_brushes.end();
		std::advance(last, -1);
		position = last;
	}
	m_modified = true;
	fill_brush_list();
	brush_list().select(std::distance(m_brushes.begin(), position));
	update_buttons();
}

void t_obstacle_brush_customize_page::on_export_brush_text_clicked()
{
	std::string path;

	if (!prompt_for_file_name(k_brush_text_file_name, k_text_file_filter_name_str, std::string(".") + k_text_file_extension, false, path))
		return;

	try
	{
		write_file(path, [&](std::filebuf& file) {
			std::ostream      stream(&file);
			t_text_tag        tag = make_text_tag(k_brush_list_tag);

			write_text_tag(stream, tag);

			t_obstacle_paint_brush_list::iterator brush;

			for (brush = m_brushes.begin(); brush != m_brushes.end(); ++brush)
			{
				write_text_tag(stream, make_text_tag(k_brush_tag, tag));
				export_text(stream, brush->get_name());
				write_text_tag(stream, make_text_tag(k_brush_description_tag, tag));
				export_text(stream, brush->get_description());

				t_obstacle_paint_brush::t_layer_list::iterator layer;

				for (layer = brush->begin(); layer != brush->end(); layer++)
				{
					t_obstacle_paint_brush_layer::t_entry_list::iterator entry;

					for (entry = layer->get_entries().begin(); entry != layer->get_entries().end(); ++entry)
						entry->get_object()->export_text(stream);
				}
			}
			write_text_tag(stream, make_text_tag(k_end_brush_list_tag, tag));
			return stream.good();
		});
		fileWritten(path);
	}
	catch (std::exception const&)
	{
		messageBox(k_failed_to_save_doc, text(), Buttons::OK, Sign::Error);
		return;
	}
}

// Retail bug: a file that cannot be read gets the message for one that cannot be saved.
void t_obstacle_brush_customize_page::on_import_brush_text_clicked()
{
	std::string path;

	if (!prompt_for_file_name(k_brush_text_file_name, k_text_file_filter_name_str, std::string(".") + k_text_file_extension, true, path))
		return;

	try
	{
		t_obstacle_paint_brush_list brushes = m_brushes;
		std::ifstream               stream(path, std::ios::binary);
		t_text_tag                  tag = make_text_tag(k_brush_list_tag);

		read_text_tag(stream, tag);

		t_obstacle_paint_brush_list::iterator brush;

		for (brush = brushes.begin(); brush != brushes.end(); ++brush)
		{
			read_text_tag(stream, make_text_tag(k_brush_tag, tag));
			brush->set_name(import_text(stream));
			read_text_tag(stream, make_text_tag(k_brush_description_tag, tag));
			brush->set_description(import_text(stream));

			t_obstacle_paint_brush::t_layer_list::iterator layer;

			for (layer = brush->begin(); layer != brush->end(); layer++)
			{
				for (i32 i = 0; i < layer->get_entries().size(); ++i)
					layer->get_entry(i).get_object()->import_text(stream);
			}
		}
		read_text_tag(stream, make_text_tag(k_end_brush_list_tag, tag));
		m_brushes.swap(brushes);
	}
	catch (std::exception const&)
	{
		messageBox(k_failed_to_save_doc, text(), Buttons::OK, Sign::Error);
		return;
	}
	m_modified = true;
	fill_brush_list();
}

// Without a selection the original's dialog gets an uninitialized pointer. The list's double click
// can come here then.
void t_obstacle_brush_customize_page::edit_brush()
{
	i32                     index = brush_list().selected();
	t_obstacle_paint_brush* brush = nullptr;

	if (index >= 0)
	{
		t_obstacle_paint_brush_list::iterator position = m_brushes.begin();

		std::advance(position, index);
		brush = &*position;
	}
	if (brush == nullptr)
		return;

	t_obstacle_brush_properties_dialog dialog(*brush, m_metagroup);

	if (dialog.run() == IDOK)
	{
		m_modified = true;
		fill_brush_list();
	}
}

void t_obstacle_brush_customize_page::fill_brush_list()
{
	i32 index = brush_list().selected();

	brush_list().clear();
	for (t_obstacle_paint_brush_list::iterator brush = m_brushes.begin(); brush != m_brushes.end(); ++brush)
		brush_list().add(brush->get_name());
	if (index < 0 && m_brushes.size() != 0)
		brush_list().select(0);
	else
		brush_list().select(index);
	update_buttons();
}

void t_obstacle_brush_customize_page::update_buttons()
{
	bool is_selected = brush_list().selected() >= 0;

	control(IDC_DELETE_OBSTACLE_BRUSH).enable(is_selected);
	control(IDC_CHANGE_OBSTACLE_BRUSH).enable(is_selected);
	control(IDC_EXPORT_OBSTACLE_BRUSH).enable(is_selected);
	control(IDC_COPY_OBSTACLE_BRUSH).enable(is_selected);
}

dialogs::List& t_obstacle_brush_customize_page::brush_list() const
{
	return get<List>(IDC_OBSTACLE_BRUSHES);
}

}
