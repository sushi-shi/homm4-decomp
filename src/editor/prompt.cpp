#include "precompiled.h"

#include "prompt.h"

#include <charconv>
#include <optional>

#include "campaign_editor_strings.h"
#include "dialogs/Dialog.h"
#include "editor_layout.h"
#include "replace_keywords.h"

namespace
{
	using namespace dialogs;

	struct t_range
	{
		i32 minimum;
		i32 maximum;
	};

	class t_prompt : public Dialog
	{
	public:
		t_prompt(std::string const& title, std::string const& prompt, std::string const& text, bool can_be_empty,
		         std::optional<t_range> range)
			: Dialog(IDD_ENTER_STRING), value(text), m_can_be_empty(can_be_empty), m_range(range)
		{
			editor::translate_dialog(*this);
			setText(title);
			control(IDC_ENTER_STRING_PROMPT).setText(prompt);
			get<Edit>(IDC_ENTER_STRING_TEXT).setDigitsOnly(range.has_value());
			bindText(IDC_ENTER_STRING_TEXT, value);
			onChange(IDC_ENTER_STRING_TEXT, &t_prompt::update);
		}

		void onInit() override
		{
			Dialog::onInit();
			update();
		}

		void onOK() override
		{
			if (!m_range || in_range())
			{
				Dialog::onOK();
				return;
			}
			messageBox(replace_keywords(k_enter_string_min_max_error, "%min", std::to_string(m_range->minimum), "%max",
			                            std::to_string(m_range->maximum)),
			           text(), Buttons::OK, Sign::Error);
		}

		i32 number() const { return m_number; }

		std::string value;

	private:
		void update() { control(IDOK).enable(m_can_be_empty || !control(IDC_ENTER_STRING_TEXT).text().empty()); }

		bool in_range()
		{
			auto const& digits = control(IDC_ENTER_STRING_TEXT).text();
			auto result = std::from_chars(digits.data(), digits.data() + digits.size(), m_number);

			return result.ec == std::errc() && m_number >= m_range->minimum && m_number <= m_range->maximum;
		}

		bool m_can_be_empty;
		std::optional<t_range> m_range;
		i32 m_number = 0;
	};
}

bool editor::enter_text(std::string& text, std::string const& title, std::string const& prompt, bool can_be_empty)
{
	t_prompt dialog(title, prompt, text, can_be_empty, std::nullopt);

	if (dialog.run() != IDOK)
		return false;
	text = dialog.value;
	return true;
}

bool editor::enter_number(i32& value, std::string const& title, std::string const& prompt, i32 minimum, i32 maximum)
{
	t_prompt dialog(title, prompt, std::to_string(value), false, t_range{ minimum, maximum });

	if (dialog.run() != IDOK)
		return false;
	value = dialog.number();
	return true;
}
