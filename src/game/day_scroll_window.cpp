#include "precompiled.h"

#include "day_scroll_window.h"
#include "calendar.h"

#include "clickable_text.h"
#include "external_string.h"
#include "format_string.h"
#include "interface_help.h"

#include "replace_keywords.h"

#include <string>

DATA_AT(0x00ab6020)
static t_external_string const k_text_date("date.adventure_frame");

VA(0x00658a10, 0x328)
std::string get_day_text(int day)
{
	int day_of_week = day % k_days_in_week + 1;
	int week = day / k_days_in_week % k_weeks_in_month + 1;
	int month = day / k_days_in_month + 1;

	std::string text = replace_keywords(k_text_date, "%day", format_string("%i", day_of_week), "%week",
	                                    format_string("%i", week), "%month", format_string("%i", month));

	return text;
}

VA(0x00658d40, 0x19)
t_day_scroll_window::t_day_scroll_window()
{
}

VA(0x00658d80, 0x192)
void t_day_scroll_window::init(t_screen_point point, t_window* parent, int day)
{
	t_scroll_window::init(point, parent, -1);
	m_day = day;
	set_text(get_day_text(day));

	t_help_block const& help = get_help_block("adventure_map");

	set_help(get_text_window(), help, "calendar");
}

VA(0x00658f20, 0x24)
void t_day_scroll_window::new_day(int day)
{
	if (day == m_day)
		return;
	m_day = day;
	m_state = k_state_closing;
	if (!is_active())
		resume_idle_processing();
}

VA(0x00658f50, 0x85)
void t_day_scroll_window::on_closed()
{
	m_state = k_state_opening;
	set_text(get_day_text(m_day));
}
