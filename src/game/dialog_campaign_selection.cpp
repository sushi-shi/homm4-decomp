#include "precompiled.h"

#include "adventure_map.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "button.h"
#include "button_cache.h"
#include "campaign_file_ref.h"
#include "campaign_position_choice_dialog.h"
#include "dialog_campaign.h"
#include "dialog_campaign_selection.h"
#include "enum_operators.h"
#include "external_string.h"
#include "font.h"
#include "format_string.h"
#include "interface_help.h"
#include "key_code.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "tile_size.h"

static int const k_campaign_count = 6; // of each version

DATA_AT(0x00ab85c0)
static t_bitmap_group_cache k_bitmaps[k_expansion_version_count] =
{
	t_bitmap_group_cache("dialog.campaign_selection"),
	t_bitmap_group_cache("dialog.storm_campaign_selection"),
	t_bitmap_group_cache("dialog.wow_campaign_selection")
};

DATA_AT(0x00985f50)
static t_standard_campaign_id const k_campaign_ids[k_expansion_version_count][k_campaign_count] =
{
	{
		k_standard_campaign_life,
		k_standard_campaign_might,
		k_standard_campaign_order,
		k_standard_campaign_nature,
		k_standard_campaign_death,
		k_standard_campaign_chaos
	},
	{
		k_standard_campaign_archmage,
		k_standard_campaign_order_chaos,
		k_standard_campaign_bard,
		k_standard_campaign_dogwoggle,
		k_standard_campaign_death_life,
		k_standard_campaign_gathering_storm
	},
	{
		k_standard_campaign_spazz_chaos,
		k_standard_campaign_mongo_might,
		k_standard_campaign_mysterio_order,
		k_standard_campaign_erutan_nature,
		k_standard_campaign_tarkin_death,
		k_standard_campaign_winds_of_war
	}
};

DATA_AT(0x00ab84a0)
static std::string const k_splashscreen_names[k_expansion_version_count][k_campaign_count] =
{
	{
		"campaign_splashscreens.192x154.life_intro",
		"campaign_splashscreens.192x154.might_intro",
		"campaign_splashscreens.192x154.order_intro",
		"campaign_splashscreens.192x154.nature_intro",
		"campaign_splashscreens.192x154.death_intro",
		"campaign_splashscreens.192x154.chaos_intro"
	},
	{
		"campaign_splashscreens.192x154.Campaign3A",
		"campaign_splashscreens.192x154.Campaign2A",
		"campaign_splashscreens.192x154.Campaign5A",
		"campaign_splashscreens.192x154.Campaign4A",
		"campaign_splashscreens.192x154.Campaign1A",
		"campaign_splashscreens.192x154.Campaign6A"
	},
	{
		"campaign_splashscreens.192x154.spazza",
		"campaign_splashscreens.192x154.mongoa",
		"campaign_splashscreens.192x154.mysterioa",
		"campaign_splashscreens.192x154.erutana",
		"campaign_splashscreens.192x154.tarkina",
		"campaign_splashscreens.192x154.wowpro"
	}
};

VA(0x006809e0, 0x135)
t_bitmap_group_cache& get_splashscreen_cache(int campaign, t_expansion_version version)
{
	static t_bitmap_group_cache caches[k_expansion_version_count][k_campaign_count];
	static bool                 is_initialized = false;

	if (!is_initialized)
	{
		is_initialized = true;
		for (int i = 0; i < k_campaign_count; i++)
		{
			for (t_expansion_version j = k_original_game; j < k_expansion_version_count; enum_incr(j))
				caches[j][i] = t_bitmap_group_cache(k_splashscreen_names[j][i]);
		}
	}
	return caches[version][campaign];
}

VA(0x00680b40, 0x190)
t_bitmap_group_cache& get_grayed_splashscreen_cache(int campaign, t_expansion_version version)
{
	static t_bitmap_group_cache caches[k_expansion_version_count][k_campaign_count];
	static bool                 is_initialized = false;

	if (!is_initialized)
	{
		is_initialized = true;
		for (int i = 0; i < k_campaign_count; i++)
		{
			for (t_expansion_version j = k_original_game; j < k_expansion_version_count; enum_incr(j))
				caches[j][i] = t_bitmap_group_cache(k_splashscreen_names[j][i] + "_grayed");
		}
	}
	return caches[version][campaign];
}

VA(0x00680cf0, 0xa5)
t_campaign_selection_dialog::t_campaign_selection_dialog(t_window* parent, t_expansion_version version)
	: t_bitmap_layer_window(NULL, t_screen_point(0, 0), NULL),
	  m_difficulty(k_difficulty_intermediate),
	  m_version(version),
	  m_guards_can_move(true)
{
	initialize();
}

void t_campaign_selection_dialog::cancel_clicked(t_button* button)
{
	close();
}

// One button for each campaign of the chosen version, showing the first frame of its splash screen.
// A campaign whose file cannot be read or which still requires other campaigns gets the grayed
// picture and is disabled, but only if a grayed picture exists: without one the button stays
// usable. The original game takes the help from the help file, the expansions show the campaign's
// own name and description. A completed campaign gets the "Completed" mark, at the offset measured
// on the first button.
VA(0x00680ec0, 0xb45)
void t_campaign_selection_dialog::create_buttons()
{
	t_screen_point        origin(0, 0);
	t_screen_rect         rect;
	t_bitmap_layer const* completed = m_bitmaps->find("Completed");
	t_screen_point        completed_position(0, 0);
	t_help_block const&   shared_help = get_help_block("shared");
	t_help_block const&   help = get_help_block("campaign_selection");
	t_button*             button;
	int                   i;

	rect = m_bitmaps->find("cancel_button")->get_rect();
	button = new t_button(g_cancel_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_campaign_selection_dialog::cancel_clicked));
	button->add_hotkey(t_key_event(k_key_escape));
	set_help(button, shared_help, "cancel");

	for (i = 0; i < k_campaign_count; i++)
	{
		std::string const&    keyword = get_keyword(k_campaign_ids[m_version][i]);
		t_bitmap_layer const* layer = m_bitmaps->find(format_string("Campaign_%d", i));

		rect = layer->get_rect();
		button = new t_button(rect.top_left(), this);
		if (i == 0 && completed != NULL)
			completed_position = completed->get_rect().top_left() - layer->get_rect().top_left();
		if (m_version == k_original_game)
			set_help(button, help, keyword);

		t_bitmap_layer const* image = get_splashscreen_cache(i, m_version).get()->find("frame 001");

		button->set_click_handler(add_2nd_argument(discard_1st_argument<t_button*, t_standard_campaign_id>(
			bound_handler(*this, &t_campaign_selection_dialog::do_campaign_dialog)), k_campaign_ids[m_version][i]));

		t_window* window = new t_bitmap_layer_window(image, origin, button);

		button->set_released_image(window);

		bool                                                 is_available = false;
		t_campaign_file_ref                                  file(k_campaign_ids[m_version][i]);
		t_counted_ptr<t_multi_scenario_campaign_file_header> header = create_multi_scenario_campaign_file_header(file, NULL);

		if (header != NULL)
		{
			t_string_vector missing_campaigns;

			if (header->has_required_campaigns(missing_campaigns))
				is_available = true;
			if (m_version != k_original_game)
			{
				button->set_help_balloon_text(header->get_name());
				button->set_right_click_text(header->get_description());
			}
		}

		t_window* disabled_window = NULL;

		if (!is_available)
		{
			t_cached_ptr<t_bitmap_group> grayed_bitmaps = get_grayed_splashscreen_cache(i, m_version).get();

			if (grayed_bitmaps != NULL)
			{
				image = grayed_bitmaps->find("frame 001");
				disabled_window = new t_bitmap_layer_window(image, origin, button);
				button->set_disabled_image(disabled_window);
				button->enable(false);
			}

			std::string       text_name = "campaign.grayed_out_help." + keyword;
			t_external_string text(text_name);

			if (text.is_found())
				button->set_right_click_text(text);
		}
		if (header != NULL && header->has_been_completed() && completed != NULL)
		{
			new t_bitmap_layer_window(completed, completed_position, window, false);
			if (disabled_window != NULL)
				new t_bitmap_layer_window(completed, completed_position, disabled_window, false);
		}
	}
}

void t_campaign_selection_dialog::create_icons()
{
	t_screen_point        position(0, 0);
	t_screen_rect         rect; // Dead in retail (never used)
	t_bitmap_layer const* layer = m_bitmaps->find("frame");
	t_window*             window = new t_bitmap_layer_window(layer, position, this);
}

DATA_AT(0x00ab8358)
static t_external_string const k_text_title("title.campaign_selection");

// Evidence: the debug build calls create_text at the end, which was empty (0x12 bytes). The code of
// Complete and of the Chinese edition shows that they have no such call.
VA(0x00681b20, 0x37c)
void t_campaign_selection_dialog::initialize()
{
	m_bitmaps = k_bitmaps[m_version].get();
	m_campaign_id = k_standard_campaign_none;

	t_screen_point        position(0, 0); // Dead in retail (never read)
	t_bitmap_layer const* layer = m_bitmaps->find("background");

	t_screen_rect rect = layer->get_rect();

	set_bitmap(layer, false);

	rect += t_screen_point((get_parent()->get_width() - rect.width()) / 2, (get_parent()->get_height() - rect.height()) / 2);
	move(rect);
	set_drop_shadow(true);

	layer = m_bitmaps->find("title");
	rect = layer->get_rect();

	t_text_window* text_window
		= new t_text_window(get_font(rect.height()), rect, this, k_text_title, t_pixel_24(0, 0, 0));

	text_window->set_center_horizontal();
	text_window->set_center_vertical();
	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	create_buttons();
	create_icons();
}

VA(0x00681ea0, 0x26e)
void t_campaign_selection_dialog::do_campaign_dialog(t_standard_campaign_id id)
{
	m_campaign_id = id;
	m_file_header = create_multi_scenario_campaign_file_header(id, NULL);
	if (m_file_header == NULL || !check_carryin_data(*m_file_header))
		return;

	t_counted_ptr<t_multi_scenario_dialog> dialog;

	dialog = new t_multi_scenario_dialog(get_main_window(), m_file_header, 0, true, NULL);
	set_visible(false);
	if (dialog->run_modal())
	{
		m_difficulty = dialog->get_difficulty();
		m_guards_can_move = dialog->guards_can_move();
		if (m_file_header->get_position_choice().is_enabled())
		{
			if (!do_campaign_position_choice_dialog(m_file_header->get_position_choice(), m_file_header->get_map_header(0),
			                                        m_player_setups))
			{
				set_visible(true);
				return;
			}
		}
		else
			create_default_player_setup_vector(m_file_header->get_map_header(0)).swap(m_player_setups);
		m_modal_result = k_result_begin;
		close();
	}
	else
		set_visible(true);
}

VA(0x00682110, 0xcf)
bool are_campaigns_available(t_expansion_version version)
{
	for (int i = 0; i < k_campaign_count; i++)
	{
		if (create_multi_scenario_campaign_file_header(k_campaign_ids[version][i], NULL) == NULL)
			return false;
	}
	return true;
}
