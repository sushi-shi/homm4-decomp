#include "precompiled.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_cache_window.h"
#include "blend_window.h"
#include "button.h"
#include "button_cache.h"
#include "creature_traits.h"
// Chosen for the match, not proven: the place of this line among the others.
#include "dialog_high_score.h"
#include "external_string.h"
#include "format_string.h"
#include "high_scores.h"
#include "interface_help.h"
#include "key_event.h"
#include "portrait_size.h"
#include "scrollbar.h"
#include "simple_dialog.h"
#include "standard_fonts.h"
#include "text_edit_window.h"
#include "text_window.h"

static int const k_entry_count = 10;
static int const k_line_count = 5;

namespace
{
	DATA_AT(0x00ab9300)
	t_bitmap_group_cache g_layout_cache("dialog.high_score");
	DATA_AT(0x00ab92f8)
	t_bitmap_group_cache g_difficulty_icons("icons.difficulty_60"); // Dead in retail (never used)

	DATA_AT(0x00ab92e0)
	t_external_string const k_text_reset("reset.high_score");
	DATA_AT(0x00ab92c8)
	t_external_string const k_text_standard("standard.high_score");
	DATA_AT(0x00ab92b0)
	t_external_string const k_text_campaign("campaign.high_score");
	DATA_AT(0x00ab9298)
	t_external_string const k_text_next("next.high_score");
	DATA_AT(0x00ab9280)
	t_external_string const k_text_title("title.high_score");
	DATA_AT(0x00ab9268)
	t_external_string const k_text_score("score.high_score");
	DATA_AT(0x00ab9250)
	t_external_string const k_text_days("days.high_score");
	DATA_AT(0x00ab9238)
	t_external_string const k_text_confirm_reset("confirm_reset.high_score");
}

class t_high_score_dialog::t_impl
{
public:
	t_impl(t_high_score_dialog& dialog, t_high_scores& high_scores, bool show_standard);

	t_text_window* add_text(std::string const& text, std::string const& name, int line_count, bool is_font_size,
	                        bool center);
	t_text_window* add_text(std::string const& text, std::string const& name, t_screen_point offset, bool center,
	                        bool center_vertical, t_window* parent, int line_count);
	void           campaign_clicked(t_button* button);
	void           initialize();
	void           ok_clicked(t_button* button);
	void           player_name_change(t_text_edit_window* window);
	void           player_name_end_edit(t_text_edit_window* window);
	void           reset_clicked(t_button* button);
	void           scrollbar_move(t_scrollbar* scrollbar, int position);
	void           show_scores(bool edit_name);
	void           standard_clicked(t_button* button);
	void           store_player_name();

private:
	struct t_line
	{
		t_text_window*               days;
		t_blend_window*              highlight;
		t_text_window*               map_name;
		t_text_window*               rank;
		t_text_edit_window*          player_name;
		t_bitmap_layer_cache_window* portrait;
		t_text_window*               score;
	}; // SIZE(t_line, 0x1c)

	t_button*                    m_campaign_button;
	t_window*                    m_campaign_window;
	t_line                       m_campaign_lines[k_line_count];
	t_high_scores*               m_high_scores;
	int                          m_position; // the first entry that is shown
	t_cached_ptr<t_bitmap_group> m_layout;
	t_high_score_dialog*         m_dialog;
	t_scrollbar*                 m_scrollbar;
	t_button*                    m_standard_button;
	bool                         m_show_standard;
	t_window*                    m_standard_window;
	t_line                       m_standard_lines[k_line_count];
	// Dead in retail (never used). The element type is chosen, not proven.
	//
	// Evidence: it is a pointer or a plain value, by the destructor. The debug build has the
	// vectors of t_text_window*, t_window* and t_button* first in objects behind this one, so it is
	// none of them; that of t_bitmap_layer_window* stands in army_dialog, in front of it.
	std::vector<t_bitmap_layer_window*> m_windows;
}; // SIZE(t_impl, 0x154)

VA(0x006b9970, 0x18c)
t_high_score_dialog::t_impl::t_impl(t_high_score_dialog& dialog, t_high_scores& high_scores, bool show_standard)
	: m_high_scores(&high_scores), m_position(0), m_layout(g_layout_cache.get()), m_dialog(&dialog),
	  m_show_standard(show_standard)
{
	t_bitmap_layer const* layer = m_layout->find("background");

	m_dialog->set_bitmap(layer, false);
	initialize();

	t_screen_rect rect = m_layout->get_rect();
	t_screen_rect parent_rect = m_dialog->get_parent()->get_client_rect();

	m_dialog->move(t_screen_rect((parent_rect.size() - rect.size()) / 2, rect.size()));
}

VA(0x006b9b00, 0x1785)
void t_high_score_dialog::t_impl::initialize()
{
	t_screen_point        offset(0, 0);
	t_screen_rect         rect;
	t_help_block const&   shared_help = get_help_block("shared");
	t_help_block const&   help = get_help_block("high_score");
	t_bitmap_layer const* layer;
	t_button*             button;

	layer = m_layout->find("reset_button");
	button = new t_button(g_large_button.get(), layer->get_rect().top_left(), m_dialog, k_text_reset);
	button->set_click_handler(bound_handler(*this, &t_impl::reset_clicked));
	set_help(button, help, "reset");
	layer = m_layout->find("standard_button");
	m_standard_button = new t_button(g_large_button.get(), layer->get_rect().top_left(), m_dialog, k_text_standard);
	m_standard_button->set_click_handler(bound_handler(*this, &t_impl::standard_clicked));
	set_help(m_standard_button, help, "standard");
	layer = m_layout->find("campaign_button");
	m_campaign_button = new t_button(g_large_button.get(), layer->get_rect().top_left(), m_dialog, k_text_campaign);
	m_campaign_button->set_click_handler(bound_handler(*this, &t_impl::campaign_clicked));
	set_help(m_campaign_button, help, "campaign");
	layer = m_layout->find("ok_button");
	button = new t_button(g_large_button.get(), layer->get_rect().top_left(), m_dialog, k_text_next);
	button->set_click_handler(bound_handler(*this, &t_impl::ok_clicked));
	set_help(button, shared_help, "ok");
	button->add_hotkey(t_key_event(k_key_enter));
	layer = m_layout->find("scrollbar");
	rect = layer->get_rect();
	m_scrollbar = new t_scrollbar(rect.top_left(), rect.height(), m_dialog, 0, k_entry_count, true);
	m_scrollbar->set_handler(bound_handler(*this, &t_impl::scrollbar_move));
	m_scrollbar->set_limits(0, k_entry_count - k_line_count);
	m_scrollbar->set_position(0);
	add_text(k_text_title, "title_text", 1, false, true);

	t_screen_point first_position;
	t_screen_point position;

	m_standard_window = new t_window(m_layout->get_rect(), t_window::k_invisible, m_dialog);
	m_campaign_window = new t_window(m_layout->get_rect(), t_window::k_invisible, m_dialog);
	m_campaign_window->set_visible(false);

	t_line*                      line = NULL;
	t_window*                    parent = NULL;
	t_bitmap_layer_cache_window* portrait = NULL;
	t_window*                    window; // the parent keeps it
	int                          i;

	first_position = m_layout->find("position_1")->get_rect().top_left();
	layer = m_layout->find("creature_ring");
	for (i = 0; i < k_line_count; i++)
	{
		rect = m_layout->find(format_string("position_%d", i + 1))->get_rect();
		offset = rect.top_left();
		offset -= first_position;
		position = offset + layer->get_rect().top_left();
		window = new t_bitmap_layer_window(layer, position, m_dialog, false);
	}
	for (i = 0; i < k_entry_count; i++)
	{
		t_high_score_entry const* entry;

		if (m_show_standard)
			entry = m_high_scores->get_standard_entry(i);
		else
			entry = m_high_scores->get_campaign_entry(i);
		if (m_position == 0 && entry->is_highlighted())
			m_position = i;
	}
	for (i = 0; i < k_entry_count; i++)
	{
		int line_number;

		if (i < k_line_count)
		{
			line_number = i;
			line = &m_standard_lines[line_number];
			parent = m_standard_window;
		}
		else
		{
			line_number = i % k_line_count;
			line = &m_campaign_lines[line_number];
			parent = m_campaign_window;
		}
		rect = m_layout->find(format_string("position_%d", line_number + 1))->get_rect();
		offset = rect.top_left();
		offset -= first_position;
		layer = m_layout->find("creature_portrait");
		position = offset + layer->get_rect().top_left();
		portrait = new t_bitmap_layer_cache_window(t_cached_ptr<t_bitmap_layer>(), position, parent, false);
		line->portrait = portrait;

		std::string text = "";

		line->rank = add_text(text, "rank_text", offset, true, true, parent, 1);
		line->days = add_text(text, "days_text", offset, true, true, parent, 1);
		line->score = add_text(text, "score_text", offset, true, true, parent, 1);
		line->highlight = new t_blend_window(t_pixel_24(0, 0, 200), 3, rect, parent);
		line->highlight->set_visible(false);

		t_handler_1<t_text_edit_window*> handler;
		t_screen_rect                    player_rect(m_layout->find("player_text")->get_rect());

		player_rect += offset;
		line->player_name = new t_text_edit_window(get_font(player_rect.height()), player_rect, parent, "", t_pixel_24(0, 0, 0));
		line->player_name->set_drop_shadow(true, t_pixel_24(200, 200, 200));
		line->player_name->set_center_horizontal();
		line->player_name->set_center_vertical();
		handler = bound_handler(*this, &t_impl::player_name_change);
		line->player_name->set_change_handler(handler);
		handler = bound_handler(*this, &t_impl::player_name_end_edit);
		line->player_name->set_end_edit_handler(handler);
		line->map_name = add_text(text, "map_text", offset, true, true, parent, 1);
	}
	show_scores(true);
	// Retail bug: with a new result that is not the best of all this moves the bar, and
	// scrollbar_move() ends the editing of the name, which show_scores() has just begun.
	m_scrollbar->set_position(m_position);
}

void t_high_score_dialog::t_impl::player_name_change(t_text_edit_window* window)
{
}

VA(0x006bb290, 0x2c)
void t_high_score_dialog::t_impl::player_name_end_edit(t_text_edit_window* window)
{
	store_player_name();
	write_high_scores_file(m_high_scores);
}

VA(0x006bb2c0, 0x24)
void t_high_score_dialog::t_impl::campaign_clicked(t_button* button)
{
	m_show_standard = false;
	m_scrollbar->set_position(0);
	show_scores(false);
}

// Retail bug: a new name gets into the file only with the key Enter. This button drops it.
VA(0x006bb2f0, 0x10)
void t_high_score_dialog::t_impl::ok_clicked(t_button* button)
{
	m_dialog->close();
}

VA(0x006bb300, 0x1e9)
void t_high_score_dialog::t_impl::reset_clicked(t_button* button)
{
	if (yes_no_dialog(k_text_confirm_reset, true))
	{
		t_counted_ptr<t_high_scores> high_scores(new t_high_scores);

		write_high_scores_file(high_scores);
		*m_high_scores = *high_scores;
		show_scores(false);
	}
}

VA(0x006bb4f0, 0x1f)
void t_high_score_dialog::t_impl::scrollbar_move(t_scrollbar* scrollbar, int position)
{
	store_player_name();
	m_position = position;
	show_scores(false);
}

VA(0x006bb510, 0x109)
void t_high_score_dialog::t_impl::store_player_name()
{
	for (int i = m_position, index = 0; i <= m_position + k_line_count - 1; index++, i++)
	{
		t_line*                   line;
		t_high_score_entry const* entry;

		if (m_show_standard)
		{
			line = &m_standard_lines[index];
			entry = m_high_scores->get_standard_entry(i);
		}
		else
		{
			line = &m_campaign_lines[index];
			entry = m_high_scores->get_campaign_entry(i);
		}
		if (entry->is_highlighted())
		{
			line->player_name->on_keyboard_focus_lost();
			const_cast<t_high_score_entry*>(entry)->set_player_name(line->player_name->get_text());
			break;
		}
	}
}

VA(0x006bb620, 0x416)
void t_high_score_dialog::t_impl::show_scores(bool edit_name)
{
	t_screen_point               first_position;
	// Chosen for the match, not proven: the debug build has two objects with a constructor and 7
	// bytes here that nothing reads; types and names are ours.
	t_screen_point               position;
	t_screen_point               offset;
	t_text_window*               window = NULL;
	t_line*                      line = NULL;
	t_high_score_entry const*    entry = NULL;
	t_cached_ptr<t_bitmap_layer> portrait;

	m_standard_window->set_visible(m_show_standard);
	m_campaign_window->set_visible(!m_show_standard);
	m_standard_button->enable(!m_show_standard);
	m_campaign_button->enable(m_show_standard);
	first_position = m_layout->find("position_1")->get_rect().top_left(); // Dead in retail (never read)
	int index = 0;

	for (int i = m_position; i <= m_position + k_line_count - 1; i++)
	{
		if (m_show_standard)
		{
			line = &m_standard_lines[index];
			entry = m_high_scores->get_standard_entry(i);
		}
		else
		{
			line = &m_campaign_lines[index];
			entry = m_high_scores->get_campaign_entry(i);
		}
		if (entry->get_portrait_type() != k_creature_none)
		{
			portrait = get_creature_portrait(entry->get_portrait_type(), k_small_portrait_size);
			line->portrait->set_bitmap(portrait, false);
		}
		line->rank->set_text(format_string("%d", i + 1));
		line->days->set_text(format_string("%s: %s", k_text_days.c_str(), entry->get_days().c_str()));
		line->score->set_text(format_string("%s: %s", k_text_score.c_str(), entry->get_score().c_str()));
		line->player_name->set_text(entry->get_player_name());
		line->map_name->set_text(entry->get_map_name());
		if (entry->is_highlighted())
		{
			line->player_name->enable(true);
			line->highlight->set_visible(true);
			if (edit_name)
				line->player_name->begin_edit();
		}
		else
		{
			line->player_name->enable(false);
			line->highlight->set_visible(false);
		}
		index++;
	}
}

VA(0x006bba40, 0x24)
void t_high_score_dialog::t_impl::standard_clicked(t_button* button)
{
	m_show_standard = true;
	m_scrollbar->set_position(0);
	show_scores(false);
}

VA(0x006bba70, 0x261)
t_text_window* t_high_score_dialog::t_impl::add_text(std::string const& text, std::string const& name, int line_count,
                                                     bool is_font_size, bool center)
{
	t_screen_rect         rect;
	t_cached_ptr<t_font>  font;
	t_text_window*        window;
	t_bitmap_layer const* layer = m_layout->find(name);

	rect = layer->get_rect();
	if (is_font_size)
		font = get_font(line_count);
	else
		font = get_font(rect.height() / line_count);
	window = new t_text_window(font, rect, m_dialog, text, t_pixel_24(0, 0, 0));
	if (center)
		window->set_justification(k_justify_center);
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	return window;
}

VA(0x006bbce0, 0x21d)
t_text_window* t_high_score_dialog::t_impl::add_text(std::string const& text, std::string const& name,
                                                     t_screen_point offset, bool center, bool center_vertical,
                                                     t_window* parent, int line_count)
{
	t_screen_rect         rect;
	t_cached_ptr<t_font>  font;
	t_text_window*        window;
	t_bitmap_layer const* layer = m_layout->find(name);

	rect = layer->get_rect();
	font = get_font(rect.height() / line_count);
	rect += offset;
	window = new t_text_window(font, rect, parent, text, t_pixel_24(0, 0, 0));
	if (center)
		window->set_justification(k_justify_center);
	if (center_vertical)
		window->set_center_vertical();
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	return window;
}

VA(0x006bbf00, 0x8a)
t_high_score_dialog::t_high_score_dialog(t_window* parent, t_high_scores& high_scores, bool show_standard)
	: t_bitmap_layer_window(NULL, t_screen_point(0, 0), parent), m_impl(new t_impl(*this, high_scores, show_standard))
{
}

VA(0x006bbfb0, 0xd8)
t_high_score_dialog::~t_high_score_dialog()
{
}
