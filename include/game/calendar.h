// The weeks and months of the game. The first day has the number 0.
//
// Evidence: the names are ours, that of the file too. adv_windmill counts the days of a week, but
// its object has only the initializers that it gets without adventure_map.h.
#ifndef CALENDAR_H
#define CALENDAR_H

int const k_days_in_week = 7;
int const k_weeks_in_month = 4;
int const k_days_in_month = k_weeks_in_month * k_days_in_week;

#endif
