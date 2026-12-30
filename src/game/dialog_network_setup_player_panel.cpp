// The line of one player in the dialog before a network game (network_setup.h).
#include "precompiled.h"

#include "network_setup.h"

#include "bitmap_group_cache.h"
#include "bitmap_group_window.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "external_string.h"
#include "interface_help.h"
#include "network_manager.h"
#include "player_name_value.h"
#include "player_setup.h"
#include "standard_fonts.h"
#include "streambuf_operators.h"
#include "text_edit_window.h"
#include "toggle_button.h"
#include "town_type.h"

static int const k_team_count = 6;

DATA_AT(0x00ab9b98)
static bool g_frame_names_ready = false;
DATA_AT(0x00ab9b90)
static t_bitmap_group_cache const k_flags("icons.flags.38");
DATA_AT(0x00ab9b88)
static t_bitmap_group_cache const k_arrows("button.arrows");
DATA_AT(0x00ab9b85)
static t_pixel_24 const k_dimmed_color(150, 150, 150);
DATA_AT(0x00ab9b80)
static t_pixel_24 const k_normal_color(0, 0, 0);

VA(0x006e81c0, 0xd4)
void set_pressed(t_button* button, bool pressed)
{
	t_handler_1<t_button*> handler = button->get_click_handler();

	button->set_click_handler(t_handler_1<t_button*>());
	button->set_pressed(pressed);
	button->set_click_handler(handler);
}

DATA_AT(0x00ab9b70)
std::vector<std::string> t_network_setup::t_player_panel::g_alignment_frames;
DATA_AT(0x00ab9b58)
std::vector<std::string> t_network_setup::t_player_panel::g_team_frames;
DATA_AT(0x00ab9b48)
std::vector<std::string> t_network_setup::t_player_panel::g_color_frames;

VA(0x006e84e0, 0x4a)
t_network_setup::t_player_panel::t_player_panel()
{
	m_color_window = NULL;
	m_alignment_down_button = NULL;
	m_alignment = 0;
	m_alignment_window = NULL;
	m_alignment_up_button = NULL;
	m_human_button = NULL;
	m_ready_button = NULL;
	m_is_human = false;
	m_can_be_human = false;
	m_is_local = false;
	m_is_ready = false;
	m_is_visible = true;
	m_network_id = k_no_network_player;
	m_name_window = NULL;
	m_name_background = NULL;
	m_team_color_window = NULL;
	m_team_window = NULL;
}

VA(0x006e8530, 0x2e)
void t_network_setup::t_player_panel::set_name_dimmed(bool dimmed)
{
	m_name_window->set_color(dimmed ? k_dimmed_color : k_normal_color);
}

VA(0x006e8560, 0x4)
bool t_network_setup::t_player_panel::can_be_human() const
{
	return m_can_be_human;
}

VA(0x006e8570, 0x4)
bool t_network_setup::t_player_panel::is_human() const
{
	return m_is_human;
}

VA(0x006e8580, 0x4)
bool t_network_setup::t_player_panel::is_ready() const
{
	return m_is_ready;
}

VA(0x006e8590, 0x143)
void t_network_setup::t_player_panel::get_setup(t_player_setup& setup) const
{
	setup.name = m_name_window->get_text();
	setup.color = m_color;
	setup.is_human = m_is_human;
	setup.alignment = t_town_type(m_alignments[m_alignment]);
	setup.network_id = m_network_id;
}

// Evidence: the Mac version has the eight functions from here in this order (0x62e6a0 to 0x62e630).
unsigned long t_network_setup::t_player_panel::get_network_id() const
{
	return m_network_id;
}

VA(0x006e86e0, 0x4)
t_player_color t_network_setup::t_player_panel::get_color() const
{
	return m_color;
}

t_toggle_button* t_network_setup::t_player_panel::get_human_button() const
{
	return m_human_button;
}

VA(0x006e86f0, 0x4)
t_toggle_button* t_network_setup::t_player_panel::get_ready_button() const
{
	return m_ready_button;
}

t_button* t_network_setup::t_player_panel::get_alignment_up_button() const
{
	return m_alignment_up_button;
}

VA(0x006e8700, 0x4)
t_button* t_network_setup::t_player_panel::get_alignment_down_button() const
{
	return m_alignment_down_button;
}

int t_network_setup::t_player_panel::get_alignment() const
{
	return m_alignment;
}

t_text_edit_window* t_network_setup::t_player_panel::get_name_window() const
{
	return m_name_window;
}

VA(0x006e8710, 0x503)
void t_network_setup::t_player_panel::initialize_frame_names()
{
	if (!g_frame_names_ready)
	{
		g_color_frames.resize(k_player_color_count);
		g_color_frames[k_player_red] = "Red";
		g_color_frames[k_player_blue] = "Blue";
		g_color_frames[k_player_green] = "Green";
		g_color_frames[k_player_orange] = "Orange";
		g_color_frames[k_player_purple] = "Purple";
		g_color_frames[k_player_teal] = "Teal";
		g_color_frames[k_player_gray] = "Grey";
		g_alignment_frames.resize(k_town_type_count);
		g_alignment_frames[k_town_life] = "Life";
		g_alignment_frames[k_town_order] = "Order";
		g_alignment_frames[k_town_death] = "Death";
		g_alignment_frames[k_town_chaos] = "Chaos";
		g_alignment_frames[k_town_nature] = "Nature";
		g_alignment_frames[k_town_might] = "Might";
		g_team_frames.resize(k_team_count + 1);
		g_team_frames[0] = "team_1";
		g_team_frames[1] = "team_2";
		g_team_frames[2] = "team_3";
		g_team_frames[3] = "team_4";
		g_team_frames[4] = "team_5";
		g_team_frames[5] = "team_6";
		g_frame_names_ready = true;
	}
}

VA(0x006e8c20, 0x27b)
bool t_network_setup::t_player_panel::write(std::streambuf& stream) const
{
	put(stream, m_network_id);
	put(stream, m_can_be_human);
	put(stream, m_is_human);
	put(stream, m_is_ready);
	write_string16(stream, m_name_window->get_text());
	put(stream, m_color);
	stream << m_team;

	int count = m_alignments.size();

	stream << count;
	for (int i = 0; i < count; i++)
	{
		int alignment = m_alignments[i];

		stream << alignment;
	}
	stream << m_alignment;
	return true;
}

VA(0x006e8ea0, 0x3a2)
bool t_network_setup::t_player_panel::read(std::streambuf& stream)
{
	unsigned long network_id = get<unsigned long>(stream);

	set_network_id(network_id);
	stream >> m_can_be_human;
	set_can_be_human(m_can_be_human);
	stream >> m_is_human;
	set_human(m_is_human);
	stream >> m_is_ready;
	set_ready(m_is_ready);
	m_ready_button->set_locked(true);

	std::string name;

	read_string16(stream, name);
	set_name(name);
	m_name_window->set_text(name);
	set_color(get<t_player_color>(stream));
	stream >> m_team;
	set_team(m_team);

	int count;

	stream >> count;
	m_alignments.resize(count);
	for (int i = 0; i < count; i++)
	{
		int alignment;

		stream >> alignment;
		m_alignments[i] = alignment;
	}
	stream >> m_alignment;
	select_alignment(m_alignment);
	return true;
}

// Evidence: the frame proves that the height of the name is set before its width.
VA(0x006e9270, 0x11a4)
void t_network_setup::t_player_panel::create_windows(t_network_setup* setup, t_screen_point const& position,
                                                     t_help_block const& help)
{
	struct t_layout
	{
		t_screen_rect panel;
		t_screen_rect ready_button;
		t_screen_rect name;
		t_screen_rect name_background;
		t_screen_rect human_button;
		t_screen_rect color;
		t_screen_rect arrows;
		t_screen_rect team;
	};

	DATA_AT(0x00ab9ac0)
	static t_layout layout;
	DATA_AT(0x00ab9abc)
	static bool layout_is_known;

	if (!layout_is_known)
	{
		layout.panel = setup->find_rect("Player_1");
		layout.color = setup->find_rect("Player_Flag");
		layout.arrows = setup->find_rect("Alignment_Arrows");
		layout.name_background = setup->find_rect("Player_Backdrop_Frame");
		layout.name = setup->find_rect("Player_Name");
		layout.ready_button = setup->find_rect("ready_checkbox");
		layout.team = setup->find_rect("Team_Flag");
		layout.human_button = setup->find_rect("human_checkbox");
		layout_is_known = true;
	}

	t_screen_rect rect = layout.panel + position;

	m_window = new t_window(rect, k_invisible, setup);

	// Evidence: one variable for all eight places. The Mac version keeps them in one place of its
	// frame, where every other object has its own; the code of the Chinese edition needs it too.
	t_screen_point offset = layout.color.top_left() - layout.panel.top_left();

	m_color_window = new t_bitmap_group_window(k_flags.get(), offset, 0, m_window);
	set_help(m_color_window, help, "player_color");
	m_alignment_window = new t_bitmap_group_window(k_flags.get(), offset, 0, m_window);
	set_help(m_alignment_window, help, "player_color");

	offset = layout.team.top_left() - layout.panel.top_left();

	m_team_color_window = new t_bitmap_group_window(k_flags.get(), offset, 0, m_window);
	set_help(m_team_color_window, help, "team");
	m_team_window = new t_bitmap_group_window(k_flags.get(), offset, 0, m_window);
	set_help(m_team_window, help, "team");

	offset = layout.name_background.top_left() - layout.panel.top_left();

	m_name_background
	    = new t_bitmap_layer_window(setup->get_bitmaps()->find("Player_Background"), offset, m_window, false);
	set_help(m_name_background, help, "player_name");

	offset = layout.name.top_left() - layout.panel.top_left();

	t_screen_rect name_rect;

	name_rect.bottom = layout.name.height();
	name_rect.right = layout.name.width();
	name_rect += offset;
	m_name_window = new t_text_edit_window(get_font(layout.name.height() / 2), name_rect, m_window, "", k_normal_color);
	set_help(m_name_window, help, "player_name");
	m_name_window->enable(false);

	offset = layout.human_button.top_left() - layout.panel.top_left();

	m_human_button = new t_toggle_button(g_checkbox.get(), offset, m_window, false, "");
	set_help(m_human_button, help, "human");

	offset = layout.ready_button.top_left() - layout.panel.top_left();

	m_ready_button = new t_toggle_button(g_checkbox.get(), offset, m_window, false, "");
	set_help(m_ready_button, help, "ready");

	offset = layout.arrows.top_left() - layout.panel.top_left();

	m_alignment_up_button = create_button(k_arrows.get(), "alignment_up", m_window, -offset);
	set_help(m_alignment_up_button, help, "alignment");

	offset = layout.arrows.top_left() - layout.panel.top_left();

	m_alignment_down_button = create_button(k_arrows.get(), "alignment_down", m_window, -offset);
	set_help(m_alignment_down_button, help, "alignment");
	m_alignment_up_button->set_visible(false);
	m_alignment_down_button->set_visible(false);
}

VA(0x006ea430, 0x1b8)
void t_network_setup::t_player_panel::reset()
{
	m_alignment = 0;
	m_is_human = false;
	m_is_local = false;
	m_can_be_human = false;
	m_is_visible = true;
	m_is_ready = false;
	m_window->set_visible(false);
	m_color_window->set_visible(true);
	m_alignment_window->set_visible(true);
	m_team_color_window->set_visible(true);
	m_team_window->set_visible(true);
	m_name_background->set_visible(true);
	m_name_window->set_visible(true);
	m_name_window->enable(false);
	m_name_window->set_color(k_normal_color);
	m_human_button->set_visible(false);
	m_human_button->set_locked(true);
	m_human_button->set_pressed(false);
	m_ready_button->set_visible(false);
	m_ready_button->set_locked(true);
	m_ready_button->set_pressed(false);
	enable_alignment_buttons(false);
	show_alignment_buttons(false);
}

VA(0x006ea5f0, 0x2f)
void t_network_setup::t_player_panel::next_alignment()
{
	m_alignment++;
	if (m_alignment >= m_alignments.size())
		m_alignment = 0;
	select_alignment(m_alignment);
}

VA(0x006ea620, 0x33)
void t_network_setup::t_player_panel::previous_alignment()
{
	m_alignment--;
	if (m_alignment < 0)
		m_alignment = m_alignments.size() - 1;
	select_alignment(m_alignment);
}

// Both tests of the number say the same. One below 0 does not pass either: size() is unsigned.
VA(0x006ea660, 0x152)
void t_network_setup::t_player_panel::select_alignment(int index)
{
	if (m_alignments.size() <= index || index >= m_alignments.size())
		return;
	m_alignment = index;

	int alignment = m_alignments[index];

	initialize_frame_names();
	if (alignment == k_town_none)
		m_alignment_window->set_frame("Random");
	else
		m_alignment_window->set_frame(g_alignment_frames[alignment]);
}

VA(0x006ea7c0, 0xfb)
void t_network_setup::t_player_panel::set_alignments(t_town_type_set alignments)
{
	clear_alignments();
	for (int i = 0; i < k_town_type_count; i++)
	{
		if (alignments.test(i))
			m_alignments.push_back(i);
	}
	m_alignment = 0;
	if (m_alignments.size() > 0)
	{
		if (m_alignments.size() == 1)
			select_alignment(0);
		else
		{
			m_alignments.push_back(k_town_none);
			m_alignment = m_alignments.size() - 1;
			select_alignment(m_alignment);
		}
	}
}

VA(0x006ea8c0, 0x1ab)
void t_network_setup::t_player_panel::add_alignment(int alignment)
{
	m_alignments.push_back(alignment);
}

VA(0x006eaa70, 0x38)
void t_network_setup::t_player_panel::clear_alignments()
{
	m_alignments.clear();
}

VA(0x006eaab0, 0x6e)
void t_network_setup::t_player_panel::set_name(std::string name)
{
	m_name_window->set_text(name);
}

VA(0x006eab20, 0x3e)
void t_network_setup::t_player_panel::set_color(t_player_color color)
{
	if (color < k_player_color_count)
	{
		initialize_frame_names();
		m_color = color;
		m_color_window->set_frame(g_color_frames[color]);
		m_team_color_window->set_frame(g_color_frames[color]);
	}
}

// Retail bug: the frame of the team after the last one has no name.
VA(0x006eab60, 0x2c)
void t_network_setup::t_player_panel::set_team(int team)
{
	initialize_frame_names();
	if (team <= k_team_count)
	{
		m_team = team;
		m_team_window->set_frame(g_team_frames[team]);
	}
}

VA(0x006eab90, 0x23)
void t_network_setup::t_player_panel::set_can_be_human(bool can_be_human)
{
	m_can_be_human = can_be_human;
	m_human_button->set_locked(!can_be_human);
	m_human_button->set_visible(can_be_human);
}

VA(0x006eabc0, 0x10)
void t_network_setup::t_player_panel::set_human_button_locked(bool locked)
{
	m_human_button->set_locked(locked);
}

VA(0x006eabd0, 0x54)
void t_network_setup::t_player_panel::set_network_id(unsigned long id)
{
	m_network_id = id;
	m_is_local = get_network_manager()->get_local_player_id() == id;
}

DATA_AT(0x00ab9aa8)
static t_external_string const k_text_computer("multiplayer_host_computer");

VA(0x006ead40, 0x26a)
void t_network_setup::t_player_panel::set_human(bool is_human)
{
	m_is_human = is_human;
	if (!is_human)
	{
		m_name_window->set_text(k_text_computer);
		m_network_id = k_no_network_player;
		m_is_local = false;
	}
	else
	{
		std::string name;

		get_network_manager()->get_player_name(m_network_id, name);
		m_name_window->set_text(name);
	}

	bool can_change = m_is_local && is_human;

	::set_pressed(m_human_button, is_human);
	m_human_button->set_locked(!m_is_local && is_human);
	m_ready_button->set_locked(!m_is_local);
	m_ready_button->set_visible(is_human);
	show_alignment_buttons(can_change);
	m_name_window->enable(m_is_local && is_human);
}

VA(0x006eafb0, 0x13)
void t_network_setup::t_player_panel::set_visible(bool visible)
{
	m_is_visible = visible;
	m_window->set_visible(visible);
}

// FLAGGED FOR CLEANUP (accepted for 100%): the last line, which is the body of set_name_dimmed().
//
// Evidence: with a call of it this function is the same, but read(), which has a copy of this one,
// is 82.49 and keeps no resize() of its own. It asks for 6 to 11 tuples more than the call gives,
// here or in one of the other functions that it copies.
VA(0x006eafd0, 0xfc)
void t_network_setup::t_player_panel::set_ready(bool ready)
{
	m_is_ready = ready;
	if (m_is_local)
		m_human_button->set_locked(ready);
	::set_pressed(m_ready_button, ready);

	bool can_change = m_is_local && !ready;

	m_name_window->enable(can_change);
	enable_alignment_buttons(can_change);
	m_name_window->set_color(ready ? k_dimmed_color : k_normal_color);
}

VA(0x006eb0d0, 0x10)
void t_network_setup::t_player_panel::set_ready_button_locked(bool locked)
{
	m_ready_button->set_locked(locked);
}

// There is nothing to choose if there is only one alignment.
VA(0x006eb0e0, 0x8e)
void t_network_setup::t_player_panel::enable_alignment_buttons(bool enabled)
{
	if (m_alignments.size() == 1)
	{
		m_alignment_up_button->enable(false);
		m_alignment_down_button->enable(false);
	}
	else
	{
		m_alignment_up_button->enable(enabled);
		m_alignment_down_button->enable(enabled);
	}
}

void t_network_setup::t_player_panel::show_alignment_buttons(bool visible)
{
	m_alignment_up_button->set_visible(visible);
	m_alignment_down_button->set_visible(visible);
	enable_alignment_buttons(visible);
}
