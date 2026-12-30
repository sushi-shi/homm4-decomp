// What happens after a combat: the losses, the booty, and the dialogs that tell of it.
//
// Evidence: the debug map has the names, but for the three functions that send
// and receive messages.
#ifndef REPORT_COMBAT_RESULTS_H
#define REPORT_COMBAT_RESULTS_H

#include "artifact.h"
#include "combat_result.h"
#include "combat_side.h"
#include "counted_ptr.h"

#include <streambuf>

class t_adventure_frame;
class t_adventure_map;
class t_army;
struct t_combat_escape_data;
class t_creature_array;
class t_creature_stack;
class t_external_string;
class t_hero;
class t_network_message;
class t_player;
class t_town;
class t_window;
struct t_adv_map_point;

// The texts of the booty's dialog.
extern t_external_string const k_text_booty_title;
extern t_external_string const k_text_booty_singular;
extern t_external_string const k_text_booty_plural;

void    auto_distribute_booty(t_creature_array& creatures, t_artifact_list& artifacts);
void    do_necromancy(t_creature_array& army, t_player* player, t_creature_array const& losses, t_hero** hero,
                      t_creature_array& raised);
t_hero* do_resurrection(t_creature_array& army, t_creature_array const& losses, t_creature_array& resurrected, bool add_to_army);
void    post_process_apply_combat_results(t_creature_array** armies, t_player** players, t_creature_array const* losses,
                                          t_combat_result result, t_adv_map_point const& location, t_adventure_frame* frame,
                                          t_town* town);
void    post_process_apply_combat_surrender(t_creature_array** armies, t_player** players, t_creature_array* losses,
                                            t_combat_result result, t_adv_map_point const& location, t_window* window,
                                            t_town* town, t_artifact_list artifacts, bool keeps_artifacts, bool const* are_real_armies,
                                            t_counted_ptr<t_army>& new_army, t_combat_escape_data const& escape_data);
void    post_process_combat_results(t_creature_array** armies, t_player** players, t_creature_array* losses,
                                    t_combat_result result, t_window* window, t_town const* town,
                                    t_combat_escape_data const& escape_data);
void    receive_combat_report(t_adventure_frame* frame, t_adventure_map* map, std::streambuf& stream);
void    receive_prisoner_message(t_adventure_frame* frame, t_network_message* message);
void    report_combat_results(t_creature_array** armies, t_player** players, t_creature_array* losses, t_combat_result result,
                              t_window* window, bool in_town, t_counted_ptr<t_creature_stack> (&leaders)[k_combat_side_count],
                              t_combat_escape_data const& escape_data);
void    send_combat_report(t_creature_array** armies, int const* player_numbers, t_creature_array const* losses,
                           t_combat_result result, t_town const* town, t_counted_ptr<t_creature_stack> (&leaders)[k_combat_side_count],
                           t_combat_escape_data const& escape_data);
void    strip_artifacts(t_creature_array& army, t_artifact_list& artifacts); // takes them away from all creatures

#endif
