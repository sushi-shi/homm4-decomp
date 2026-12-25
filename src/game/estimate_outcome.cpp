#include "precompiled.h"

#include "estimate_outcome.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "combat_escape_data.h"
#include "creature_array.h"
#include "external_string.h"
#include "ownable_garrisonable_adv_object.h"
#include "player.h"
#include "replace_keywords.h"
#include "simulated_combat.h"
#include "town.h"

#include "va.h"

enum t_estimated_outcome
{
	k_outcome_severe_loss,
	k_outcome_loss,
	k_outcome_even,
	k_outcome_win,
	k_outcome_easy_win,
	k_outcome_count
};

DATA(0x00aba6b8)
static t_external_string const k_text_outcome[k_outcome_count] =
{
	t_external_string("severe_loss.outcome"),
	t_external_string("loss.outcome"),
	t_external_string("even.outcome"),
	t_external_string("win.outcom"),
	t_external_string("easy_win.outcome")
};

static bool                run_estimate(t_creature_array& attacker, t_creature_array& defender, float effectiveness);
static t_estimated_outcome estimate_outcome(t_creature_array& attacker, t_creature_array& defender);

VA(0x00712860, 0x2f2)
std::string get_outcome_text(t_creature_array& defender)
{
	t_adventure_map*   map = defender.get_map(); // Dead in retail (never read)
	t_adventure_frame* frame = defender.get_adventure_frame();
	t_creature_array*  attacker = 0;

	attacker = frame->get_selected_creatures();
	if (attacker == 0)
		return "";

	if (same_team(attacker->get_owner(), defender.get_owner()))
		return "";

	t_estimated_outcome outcome = estimate_outcome(*attacker, defender);
	std::string         result = k_text_outcome[outcome];

	result = replace_keywords(result, "%hero_name", attacker->get_leader().get_name(true));
	return result;
}

// The outcome tells how strong the attacker would have to be to win: half as strong as it is (easy
// win), 1 / 1.2 (win), 1.2 times (even), twice (loss) or still stronger (severe loss).
static t_estimated_outcome estimate_outcome(t_creature_array& attacker, t_creature_array& defender)
{
	if (!run_estimate(attacker, defender, 2.0f))
		return k_outcome_severe_loss;
	if (!run_estimate(attacker, defender, 1.2f))
		return k_outcome_loss;
	if (!run_estimate(attacker, defender, 1.0f / 1.2f))
		return k_outcome_even;
	if (!run_estimate(attacker, defender, 0.5f))
		return k_outcome_win;
	return k_outcome_easy_win;
}

// Whether the attacker would win the combat if its creatures had `effectiveness`
// times their strength.
VA(0x00712b60, 0x1d9)
static bool run_estimate(t_creature_array& attacker, t_creature_array& defender, float effectiveness)
{
	t_creature_array*    armies[2] = {&attacker, &defender};
	t_combat_escape_data escape_data;

	escape_data.find_towns(armies[0]->get_map(), armies, armies[1]->get_position(), armies[1]->get_town(),
	                       armies[1]->get_ownable_garrison());

	t_simulated_combat combat(attacker, attacker.get_owner(), attacker.get_magic_dampener_bonus(), defender, defender.get_owner(),
	                          defender.get_magic_dampener_bonus(), *defender.get_map(), defender.get_position(),
	                          defender.get_town(), escape_data);

	combat.set_effectiveness(false, effectiveness);
	combat.set_effectiveness(true, 1.0);
	combat.run();
	return attacker_won(combat.get_result());
}
