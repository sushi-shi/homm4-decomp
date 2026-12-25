#include "precompiled.h"

#include "combat_ai_defend_action.h"

#include "battlefield.h"

#include <iostream>

// It is what is left if there is nothing better.
void t_combat_ai_defend_action::weigh_action(t_combat_ai const& ai)
{
	m_never_use = true;
}

void t_combat_ai_defend_action::perform_action()
{
	m_battlefield.defend();
}
