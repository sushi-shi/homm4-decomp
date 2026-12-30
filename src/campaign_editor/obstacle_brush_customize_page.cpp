#include "stdafx.h"
#include "obstacle_brush_customize_page.h"

#include <fstream>
#include <istream>
#include <iterator>
#include <ostream>
#include <stdexcept>
#include <string.h>

#include "campaign_doc.h"
#include "campaign_editor.h"
#include "campaign_editor_strings.h"
#include "compressed_filter.h"
#include "directory_changer.h"
#include "editor_adv_object.h"
#include "editor_adv_object_io.h"
#include "external_string.h"
#include "main_frame.h"
#include "mfc_file_buffer.h"
#include "obstacle_brush_properties_dialog.h"
#include "prompt_for_file_name.h"
#include "replace_keywords.h"
#include "resource.h"
#include "streambuf_operators.h"
#include "string_import_export.h"
#include "temporary_file.h"
#include "text_tag.h"

namespace
{

std::string const k_brush_file_extension = "h4b";

// A file with one brush.
char const           k_brush_file_signature[] = "H4BRUSH";
unsigned short const k_brush_file_version = 0;

// The texts of all brushes.
char const k_brush_text_file_name[] = "brush_test.txt";
char const k_brush_list_tag[] = "obstacle_brush_list";
char const k_end_brush_list_tag[] = "end_obstacle_brush_list";
char const k_brush_tag[] = "obstacle_brush";
char const k_brush_description_tag[] = "obstacle_brush_description";

} // namespace

VA(0x006019a0, 0x188)
t_obstacle_brush_customize_page::t_obstacle_brush_customize_page()
	: m_brushes(g_obstacle_paint_brushes)
{
	m_modified = false;
	create_dialog_template(IDD_OBSTACLE_BRUSH_CUSTOMIZE_PAGE, "obstacle_brush_customize_page", m_dialog_template);
	m_psp.dwFlags |= PSP_DLGINDIRECT;
	m_psp.pResource = m_dialog_template.get();
}

VA(0x00601bb0, 0xe8)
t_obstacle_brush_customize_page::~t_obstacle_brush_customize_page()
{
}

VA(0x00601ca0, 0x67)
void t_obstacle_brush_customize_page::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_OBSTACLE_BRUSHES, m_brush_list);
	DDX_Control(pDX, IDC_DELETE_OBSTACLE_BRUSH, m_delete_button);
	DDX_Control(pDX, IDC_CHANGE_OBSTACLE_BRUSH, m_change_button);
	DDX_Control(pDX, IDC_EXPORT_OBSTACLE_BRUSH, m_export_button);
	DDX_Control(pDX, IDC_COPY_OBSTACLE_BRUSH, m_copy_button);
}

BEGIN_MESSAGE_MAP(t_obstacle_brush_customize_page, CPropertyPage)
	ON_BN_CLICKED(IDC_RESET_OBSTACLE_BRUSHES, on_reset_button_clicked)
	ON_LBN_SELCHANGE(IDC_OBSTACLE_BRUSHES, on_brush_selected)
	ON_BN_CLICKED(IDC_CHANGE_OBSTACLE_BRUSH, on_change_button_clicked)
	ON_BN_CLICKED(IDC_ADD_OBSTACLE_BRUSH, on_add_button_clicked)
	ON_BN_CLICKED(IDC_COPY_OBSTACLE_BRUSH, on_copy_button_clicked)
	ON_BN_CLICKED(IDC_DELETE_OBSTACLE_BRUSH, on_delete_button_clicked)
	ON_BN_CLICKED(IDC_EXPORT_OBSTACLE_BRUSH, on_export_brush_clicked)
	ON_BN_CLICKED(IDC_IMPORT_OBSTACLE_BRUSH, on_import_brush_clicked)
	ON_BN_CLICKED(IDC_EXPORT_OBSTACLE_BRUSH_TEXT, on_export_brush_text_clicked)
	ON_BN_CLICKED(IDC_IMPORT_OBSTACLE_BRUSH_TEXT, on_import_brush_text_clicked)
	ON_LBN_DBLCLK(IDC_OBSTACLE_BRUSHES, on_change_button_clicked)
END_MESSAGE_MAP()

VA(0x00601d20, 0x9f)
BOOL t_obstacle_brush_customize_page::OnInitDialog()
{
	CPropertyPage::OnInitDialog();
	fill_brush_list();
	update_buttons();
	return TRUE;
}

VA(0x00601dc0, 0x3e8)
void t_obstacle_brush_customize_page::OnOK()
{
	if (m_modified)
	{
		CWaitCursor wait_cursor;

		g_obstacle_paint_brushes.swap(m_brushes);

		t_main_frame*       main_frame = g_app.get_main_frame();
		std::string const&  path = main_frame->get_directory();
		t_directory_changer directory_changer(path.c_str());
		std::string         file_name = make_temporary_file(path);
		t_temporary_file    temporary_file(file_name);

		try
		{
			std::filebuf file;

			if (file.open(file_name.c_str(), std::ios::out | std::ios::binary) == NULL)
				throw t_streambuf_write_failure();
			{
				t_deflate_filter filter(file);

				if (!g_obstacle_paint_brushes.write(filter))
					throw t_streambuf_write_failure();
			}
			if (file.close() == NULL)
				throw t_streambuf_write_failure();

			WIN32_FIND_DATA find_data;
			HANDLE          old_file = FindFirstFile(k_current_obstacle_brush_file_name.c_str(), &find_data);

			if (old_file != INVALID_HANDLE_VALUE)
			{
				FindClose(old_file);
				DeleteFile(k_current_obstacle_brush_file_name.c_str());
			}
			if (MoveFile(file_name.c_str(), k_current_obstacle_brush_file_name.c_str()))
				temporary_file.set_moved();
			else
				throw std::runtime_error("");
		}
		catch (std::exception&)
		{
			MessageBox(k_error_saving_obstacle_brushes.c_str(), NULL, MB_ICONERROR);
		}
	}
}

// Evidence: the filter is gone before the page counts as changed. A function that reads the
// brushes gets other calls.
VA(0x006021b0, 0x32d)
void t_obstacle_brush_customize_page::on_reset_button_clicked()
{
	if (MessageBox(k_reset_brush_confirm.c_str(), NULL, MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES)
		return;
	try
	{
		t_directory_changer directory_changer(g_app.get_main_frame()->get_directory().c_str());
		std::filebuf        file;

		if (file.open(k_default_obstacle_brush_file_name.c_str(), std::ios::in | std::ios::binary) != NULL)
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
		MessageBox(k_error_rereading_default_obstacle_brushes.c_str(), NULL, MB_ICONERROR);
	}
}

VA(0x006024e0, 0x5)
void t_obstacle_brush_customize_page::on_change_button_clicked()
{
	edit_brush();
}

VA(0x006024f0, 0x89)
void t_obstacle_brush_customize_page::on_brush_selected()
{
	update_buttons();
}

VA(0x00602580, 0x248)
void t_obstacle_brush_customize_page::on_add_button_clicked()
{
	t_obstacle_paint_brush             brush;
	t_obstacle_brush_properties_dialog dialog(this, brush);

	if (dialog.DoModal() == IDOK)
	{
		m_brushes.push_back(brush);
		m_modified = true;
		fill_brush_list();
		m_brush_list.SetCurSel(m_brush_list.GetCount() - 1);
		update_buttons();
	}
}

VA(0x006029a0, 0x282)
void t_obstacle_brush_customize_page::on_copy_button_clicked()
{
	int index = m_brush_list.GetCurSel();

	if (index >= 0)
	{
		t_obstacle_paint_brush_list::iterator position = m_brushes.begin();

		std::advance(position, index);

		t_obstacle_paint_brush brush = *position;

		brush.set_name(replace_keywords(k_copied_obstacle_brush_name, "%original_name", brush.get_name()));
		m_brushes.push_back(brush);
		m_modified = true;
		fill_brush_list();
		m_brush_list.SetCurSel(m_brush_list.GetCount() - 1);
		update_buttons();
	}
}

VA(0x00602d20, 0x278)
void t_obstacle_brush_customize_page::on_delete_button_clicked()
{
	int index = m_brush_list.GetCurSel();

	if (index >= 0)
	{
		t_obstacle_paint_brush_list::iterator position = m_brushes.begin();

		std::advance(position, index);

		std::string message =
		    replace_keywords(k_delete_obstacle_brush_confirm, "%brush_name", position->get_name());

		if (MessageBox(message.c_str(), NULL, MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES)
			return;
		m_brushes.erase(position);
		m_modified = true;
		fill_brush_list();
		if (index >= m_brush_list.GetCount())
			index = m_brush_list.GetCount() - 1;
		m_brush_list.SetCurSel(index);
		update_buttons();
	}
}

// A file with one brush, all of it compressed. It has the versions like the list of all brushes,
// but its own number in the place of that of the list, and no count:
//
//   0           8      10      12      14      16        20
//   +-----------+------+-------+-------+-------+---------+-------
//   | H4BRUSH\0 | file | brush | layer | entry | objects | brush
//   +-----------+------+-------+-------+-------+---------+-------
VA(0x00602fa0, 0x500)
void t_obstacle_brush_customize_page::on_export_brush_clicked()
{
	int index = m_brush_list.GetCurSel();

	if (index < 0)
		return;

	t_obstacle_paint_brush_list::iterator position = m_brushes.begin();

	std::advance(position, index);

	t_obstacle_paint_brush const& brush = *position;
	std::string                   default_name = brush.get_name() + "." + k_brush_file_extension;
	std::string                   path;

	if (!prompt_for_file_name(default_name, k_export_brush_filter_name, "." + k_brush_file_extension, false, path))
		return;

	CFileException exception;
	CFile          file;

	if (!file.Open(path.c_str(), CFile::modeCreate | CFile::modeWrite | CFile::shareExclusive, &exception))
	{
		exception.ReportError(MB_ICONERROR);
		return;
	}
	try
	{
		CWaitCursor       wait_cursor;
		t_mfc_file_buffer buffer(file);
		t_deflate_filter  filter(buffer);

		if (!write(filter, k_brush_file_signature, sizeof(k_brush_file_signature)))
			throw t_streambuf_write_failure();
		put<unsigned short>(filter, k_brush_file_version);
		put<unsigned short>(filter, t_obstacle_paint_brush::get_version());
		put<unsigned short>(filter, t_obstacle_paint_brush_layer::get_version());
		put<unsigned short>(filter, t_obstacle_paint_brush_layer_entry::get_version());
		put<int>(filter, k_adv_object_version);
		if (!brush.write(filter))
			throw t_streambuf_write_failure();
	}
	catch (CException* exception)
	{
		exception->ReportError(MB_ICONERROR);
		exception->Delete();
		return;
	}
	catch (std::exception const&)
	{
		CString message;

		message.LoadString(AFX_IDP_FAILED_TO_SAVE_DOC);
		MessageBox(message, NULL, MB_ICONERROR);
		return;
	}
}

VA(0x006034a0, 0x92a)
void t_obstacle_brush_customize_page::on_import_brush_clicked()
{
	t_obstacle_paint_brush brush;
	std::string            default_name = "";
	std::string            path;

	if (!prompt_for_file_name(default_name, k_export_brush_filter_name, "." + k_brush_file_extension, true, path))
		return;

	CFileException exception;
	CFile          file;

	if (!file.Open(path.c_str(), CFile::modeRead | CFile::shareDenyWrite, &exception))
	{
		exception.ReportError(MB_ICONERROR);
		return;
	}
	try
	{
		CWaitCursor       wait_cursor;
		t_mfc_file_buffer buffer(file);
		t_inflate_filter  filter(buffer);
		char              signature[sizeof(k_brush_file_signature)];

		if (!read(filter, signature, sizeof(signature)))
			throw t_streambuf_read_failure();
		if (memcmp(signature, k_brush_file_signature, sizeof(signature)) != 0)
			throw t_streambuf_read_failure();
		if (get<unsigned short>(filter) > k_brush_file_version)
			throw t_streambuf_read_failure();

		unsigned short               brush_version = get<unsigned short>(filter);
		unsigned short               brush_layer_version = get<unsigned short>(filter);
		unsigned short               brush_layer_entry_version = get<unsigned short>(filter);
		int                          object_version = get<int>(filter);
		t_adv_object_type_change_set change_set;

		if (!brush.read(filter, brush_version, brush_layer_version, brush_layer_entry_version, object_version,
		                k_adv_object_source_brush_import, change_set))
			throw t_streambuf_read_failure();
	}
	catch (CException* exception)
	{
		exception->ReportError(MB_ICONERROR);
		exception->Delete();
		return;
	}
	catch (std::exception const&)
	{
		CString message;

		message.LoadString(AFX_IDP_FAILED_TO_OPEN_DOC);
		MessageBox(message, NULL, MB_ICONERROR);
		return;
	}

	t_obstacle_paint_brush_list::iterator position = m_brushes.begin();

	for (; position != m_brushes.end(); ++position)
	{
		if (position->get_name() == brush.get_name())
		{
			std::string message =
			    replace_keywords(k_obstacle_brush_overwrite_existing, "%brush_name", brush.get_name());
			int answer = MessageBox(message.c_str(), NULL, MB_YESNOCANCEL | MB_ICONQUESTION);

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
	m_brush_list.SetCurSel(std::distance(m_brushes.begin(), position));
	update_buttons();
	Invalidate();
}

VA(0x00603fa0, 0x4a6)
void t_obstacle_brush_customize_page::on_export_brush_text_clicked()
{
	std::string path;

	if (!prompt_for_file_name(k_brush_text_file_name, k_text_file_filter_name_str, std::string(".") + k_text_file_extension, false, path))
		return;

	CFileException exception;
	CFile          file;

	if (!file.Open(path.c_str(), CFile::modeCreate | CFile::modeWrite | CFile::shareExclusive, &exception))
	{
		exception.ReportError(MB_ICONERROR);
		return;
	}
	try
	{
		CWaitCursor       wait_cursor;
		t_mfc_file_buffer buffer(file);
		std::ostream      stream(&buffer);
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
	}
	catch (CException* exception)
	{
		exception->ReportError(MB_ICONERROR);
		exception->Delete();
		return;
	}
	catch (std::exception const&)
	{
		CString message;

		message.LoadString(AFX_IDP_FAILED_TO_SAVE_DOC);
		MessageBox(message, NULL, MB_ICONERROR);
		return;
	}
}

// Retail bug: a file that cannot be read gets the message for one that cannot be saved.
VA(0x00604450, 0x58e)
void t_obstacle_brush_customize_page::on_import_brush_text_clicked()
{
	std::string path;

	if (!prompt_for_file_name(k_brush_text_file_name, k_text_file_filter_name_str, std::string(".") + k_text_file_extension, true, path))
		return;

	CFileException exception;
	CFile          file;

	if (!file.Open(path.c_str(), CFile::modeRead | CFile::shareDenyWrite, &exception))
	{
		exception.ReportError(MB_ICONERROR);
		return;
	}
	try
	{
		CWaitCursor                 wait_cursor;
		t_obstacle_paint_brush_list brushes = m_brushes;
		t_mfc_file_buffer           buffer(file);
		std::istream                stream(&buffer);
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
				for (int i = 0; i < layer->get_entries().size(); ++i)
					layer->get_entry(i).get_object()->import_text(stream);
			}
		}
		read_text_tag(stream, make_text_tag(k_end_brush_list_tag, tag));
		m_brushes.swap(brushes);
	}
	catch (CException* exception)
	{
		exception->ReportError(MB_ICONERROR);
		exception->Delete();
		return;
	}
	catch (std::exception const&)
	{
		CString message;

		message.LoadString(AFX_IDP_FAILED_TO_SAVE_DOC);
		MessageBox(message, NULL, MB_ICONERROR);
		return;
	}
	m_modified = true;
	fill_brush_list();
	Invalidate();
}

// Retail bug: without a selection the dialog gets an uninitialized pointer. The disabled
// Change button and the list's double-click handler share this path.
//
// Evidence: the negative selection branch at 0x6049e0+0x5c reads the untouched word at [esp+4].
VA(0x006049e0, 0xbb)
void t_obstacle_brush_customize_page::edit_brush()
{
	int                     index = m_brush_list.GetCurSel();
	t_obstacle_paint_brush* brush;

	if (index >= 0)
	{
		t_obstacle_paint_brush_list::iterator position = m_brushes.begin();

		std::advance(position, index);
		brush = &*position;
	}

	t_obstacle_brush_properties_dialog dialog(this, *brush);

	if (dialog.DoModal() == IDOK)
	{
		m_modified = true;
		fill_brush_list();
	}
}

VA(0x00604aa0, 0x149)
void t_obstacle_brush_customize_page::fill_brush_list()
{
	SetRedraw(FALSE);

	int index = m_brush_list.GetCurSel();

	m_brush_list.ResetContent();
	for (t_obstacle_paint_brush_list::iterator brush = m_brushes.begin(); brush != m_brushes.end(); ++brush)
		m_brush_list.AddString(brush->get_name().c_str());
	if (index < 0 && m_brushes.size() != 0)
		m_brush_list.SetCurSel(0);
	else
		m_brush_list.SetCurSel(index);
	SetRedraw();
	m_brush_list.Invalidate();
	update_buttons();
}
