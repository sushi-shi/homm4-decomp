// The dialog that shows the campaigns of the game or of one of its two additions.
#ifndef DIALOG_CAMPAIGN_SELECTION_H
#define DIALOG_CAMPAIGN_SELECTION_H

#include <vector>

#include "bitmap_group.h"
#include "bitmap_layer_window.h"
#include "cached_ptr.h"
#include "campaign_file_header.h"
#include "counted_ptr.h"
#include "difficulty.h"
#include "expansion_version.h"
#include "player_setup.h"
#include "standard_campaign_id.h"

class t_button;

class t_campaign_selection_dialog : public t_bitmap_layer_window
{
public:
	enum t_result // what run_modal() returns, 0 after a cancel; the name is ours
	{
		k_result_begin = 1
	};

	t_campaign_selection_dialog(t_window* parent, t_expansion_version version);

	t_standard_campaign_id get_campaign_id() const
	{
		return m_campaign_id;
	}
	t_difficulty get_difficulty() const
	{
		return m_difficulty;
	}
	bool guards_can_move() const
	{
		return m_guards_can_move;
	}
	t_counted_ptr<t_multi_scenario_campaign_file_header> get_file_header_ptr() const
	{
		return m_file_header;
	}
	std::vector<t_player_setup>& get_player_setups()
	{
		return m_player_setups;
	}

protected:
	void cancel_clicked(t_button* button);
	void create_buttons();
	void create_icons();
	void do_campaign_dialog(t_standard_campaign_id id);
	void initialize();

	t_standard_campaign_id m_campaign_id;
	t_difficulty           m_difficulty;
	t_expansion_version    m_version;
	int                    m_unknown_d4; // Dead in retail (never used): neither the debug build nor Complete names it
	int                    m_unknown_d8; // Dead in retail (never used): neither the debug build nor Complete names it

	t_counted_ptr<t_multi_scenario_campaign_file_header> m_file_header;
	bool                                                 m_guards_can_move;
	t_cached_ptr<t_bitmap_group>                         m_bitmaps;
	int                                                  m_unknown_ec; // Dead in retail (never used): neither the debug build nor Complete names it
	std::vector<t_player_setup>                          m_player_setups;
}; // SIZE(t_campaign_selection_dialog, 0x100)

// False if one of the campaigns of this version cannot be read.
bool are_campaigns_available(t_expansion_version version);

#endif
