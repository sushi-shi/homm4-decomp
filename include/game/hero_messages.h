// What a player hears about a hero that has learned something. A player at another
// computer gets it as a message.
//
// Evidence: the names are ours.
#ifndef HERO_MESSAGES_H
#define HERO_MESSAGES_H

#include <streambuf>
#include <vector>

#include "skill.h"
#include "spell.h"

class t_hero;
class t_network_message;
class t_player;
class t_window;

void receive_learned_spells(t_window* window, std::streambuf& stream);
void receive_max_level_reached(t_network_message* message, t_window* window);
void receive_new_class(std::streambuf& stream);
void send_learned_spells(t_player* player, t_hero* hero, t_skill const& skill, std::vector<t_spell> const& spells);
void send_new_class(t_player* player, t_hero* hero);
void show_learned_spells(t_window* window, t_hero* hero, t_skill const& skill, std::vector<t_spell> const& spells);
void show_max_level_reached(t_hero const& hero, t_window* window);
void show_new_class(t_hero* hero);

#endif
