// The numbers of portraits and biographies that stand for none of those that the game has.
//
// Evidence: the names are ours. Where the constants stood is not known.
#ifndef HERO_IDS_H
#define HERO_IDS_H

// The author of a map leaves the portrait of a hero open: t_hero::derandomize() takes that of a
// hero of the class and the sex.
int const k_random_portrait = -1;

// Of a portrait that belongs to no hero of the game, and of a hero without a story of the game.
//
// Evidence: an enumerator, because read_table_helper() of default_heroes (0x6675e0) fills a vector
// with it: a constant would have an address there.
enum
{
	k_no_biography = -1
};

#endif
