// The question about an object whose model has another type now than when the object was stored.
//
//     +---------------------------------------+
//     | (x)  An object with model ... was     |
//     |      saved as object type '...'       |
//     |                                       |
//     |     [Yes]    [No]    [Yes to all]     |
//     +---------------------------------------+
//
// "No" ends the loading of a map: the reader takes a missing object for a damaged file, as in the original.
#include "precompiled.h"

#include "bad_type_dialog.h"

#include "adv_object_type.h"
#include "adv_object_type_properties.h"
#include "campaign_editor_strings.h"
#include "dialogs/Dialog.h"
#include "editor_layout.h"
#include "editor_window.h"
#include "keyword_replacer.h"

namespace
{
	using namespace dialogs;

	class t_bad_type_in_file_dialog : public Dialog
	{
	public:
		t_bad_type_in_file_dialog(t_qualified_adv_object_type const& file_type, t_qualified_adv_object_type const& model_type,
		                          std::string const& model_name, t_adv_object_source source);

	protected:
		void onInit() override;
		void onCancel() override { on_no_clicked(); }

	private:
		void on_no_clicked();
		void on_yes_all_clicked();
		void on_yes_clicked();

		t_qualified_adv_object_type const& m_in_file_type;
		t_qualified_adv_object_type const& m_in_model_type;
		std::string const& m_model_name;
		t_adv_object_source m_source;
	};

	std::string replace_type_keywords(std::string const& text, std::string const& file_type, std::string const& model_type,
	                                  std::string const& model_name)
	{
		t_keyword_replacer replacer;

		replacer.add_keyword("%in_file_type", file_type);
		replacer.add_keyword("%in_model_type", model_type);
		replacer.add_keyword("%model_name", model_name);
		return replacer(text);
	}

	// The keywords of the type and of its subtypes: "town.academy".
	std::string get_type_name(t_qualified_adv_object_type const& type)
	{
		t_adv_object_type_properties const& properties = get_adv_object_type_properties(type.get());
		std::string result = properties.get_keyword();

		if (properties.get_subtype_count() > 0)
		{
			t_adv_object_major_subtype_properties const& subtype = properties.get_subtype_properties(type.major_subtype());

			result += "." + subtype.get_keyword();
			if (subtype.get_subtype_count() > 0)
				result += "." + subtype.get_subtype_properties(type.minor_subtype()).get_keyword();
		}
		return result;
	}

	t_bad_type_in_file_dialog::t_bad_type_in_file_dialog(t_qualified_adv_object_type const& file_type,
	                                                     t_qualified_adv_object_type const& model_type,
	                                                     std::string const& model_name, t_adv_object_source source)
		: Dialog(IDD_BAD_TYPE), m_in_file_type(file_type), m_in_model_type(model_type), m_model_name(model_name), m_source(source)
	{
		editor::translate_dialog(*this);
		onClick(IDCANCEL, &t_bad_type_in_file_dialog::on_no_clicked);
		onClick(IDC_YES_ALL, &t_bad_type_in_file_dialog::on_yes_all_clicked);
		onClick(IDYES, &t_bad_type_in_file_dialog::on_yes_clicked);
	}

	void t_bad_type_in_file_dialog::on_no_clicked()
	{
		close(IDNO);
	}

	void t_bad_type_in_file_dialog::on_yes_all_clicked()
	{
		close(IDC_YES_ALL);
	}

	void t_bad_type_in_file_dialog::on_yes_clicked()
	{
		close(IDYES);
	}

	void t_bad_type_in_file_dialog::onInit()
	{
		Dialog::onInit();

		std::string file_type = get_type_name(m_in_file_type);
		std::string model_type = get_type_name(m_in_model_type);
		std::string message;

		if (m_source == k_adv_object_source_file)
			message = k_bad_type_load_from_file_message_str;
		else if (m_source == k_adv_object_source_brush_import)
			message = k_bad_type_load_from_brush_import_message_str;
		else
			message = k_bad_type_paste_message_str;
		control(IDC_BAD_TYPE_MESSAGE).setText(replace_type_keywords(message, file_type, model_type, m_model_name));
	}
}

t_bad_type_answer ask_bad_type(t_qualified_adv_object_type const& file_type, t_qualified_adv_object_type const& model_type,
                               std::string const& model_name, t_adv_object_source source)
{
	switch (source)
	{
	case k_adv_object_source_file:
	case k_adv_object_source_brush_import:
	case k_adv_object_source_paste:
		switch (t_bad_type_in_file_dialog(file_type, model_type, model_name, source).run())
		{
		case IDYES:
			return k_bad_type_change;
		case IDC_YES_ALL:
			return k_bad_type_change_all;
		default:
			return k_bad_type_skip;
		}
	case k_adv_object_source_palette:
	case k_adv_object_source_brush:
	{
		std::string file_type_name = get_type_name(file_type);
		std::string model_type_name = get_type_name(model_type);
		std::string message;

		if (source == k_adv_object_source_palette)
			message = k_bad_type_load_from_aop_message_str;
		else
			message = k_bad_type_load_from_brush_message_str;
		messageBox(replace_type_keywords(message, file_type_name, model_type_name, model_name), editor::k_window_title, Buttons::OK,
		           Sign::Warning);
		return k_bad_type_change_all;
	}
	case k_adv_object_source_paste_test:
		return k_bad_type_change_all;
	case k_adv_object_source_drag:
		break;
	}
	return k_bad_type_skip;
}
