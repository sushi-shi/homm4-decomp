// The events of a hero in a map.
#ifndef HERO_EVENTS_H
#define HERO_EVENTS_H

#include <streambuf>
#include <vector>

#include "counted_ptr.h"
#include "hero_scriptable_event.h"
#include "ownable_event.h"

bool read_hero_built_in_events_from_map(std::streambuf& stream, t_counted_ptr<t_ownable_built_in_event> (&events)[k_hero_scriptable_event_count]);
bool read_hero_continuous_events_from_map(std::streambuf&                                          stream,
                                          std::vector<t_counted_ptr<t_ownable_continuous_event> >& events);
bool read_hero_timed_events_from_map(std::streambuf& stream, std::vector<t_counted_ptr<t_ownable_timed_event> >& events);
bool read_hero_triggerable_events_from_map(std::streambuf&                                           stream,
                                           std::vector<t_counted_ptr<t_ownable_triggerable_event> >& events);

#endif
