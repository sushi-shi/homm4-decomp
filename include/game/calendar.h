// The weeks and months of the game. The first day has the number 0.
#ifndef CALENDAR_H
#define CALENDAR_H

#include "fixed_ints.h"

i32 const k_days_in_week = 7;
i32 const k_weeks_in_month = 4;
i32 const k_days_in_month = k_weeks_in_month * k_days_in_week;

#endif
