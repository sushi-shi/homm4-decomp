#include "input_replay.h"

#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace platform
{
namespace
{
	// Splits a line into words; a double-quoted word may hold spaces.
	bool words(std::string const& line, std::vector<std::string>& out)
	{
		std::string::size_type at = 0;

		while (at < line.size())
		{
			if (line[at] == ' ' || line[at] == '\t' || line[at] == '\r')
			{
				++at;
				continue;
			}
			if (line[at] == '"')
			{
				std::string::size_type const end = line.find('"', at + 1);

				if (end == std::string::npos)
					return false;
				out.push_back(line.substr(at + 1, end - at - 1));
				at = end + 1;
				continue;
			}

			std::string::size_type end = line.find_first_of(" \t\r", at);

			if (end == std::string::npos)
				end = line.size();
			out.push_back(line.substr(at, end - at));
			at = end;
		}
		return true;
	}

	bool number(std::string const& word, long long& value)
	{
		char* end = nullptr;

		if (word.empty())
			return false;
		value = std::strtoll(word.c_str(), &end, 10);
		return *end == 0;
	}

	using t_kind = t_replay_action::t_kind;

	struct t_verb
	{
		char const* name;
		t_kind      kind;
		// What follows the verb.
		enum
		{
			nothing,
			point,
			name_of,
			amount
		} takes;
	};

	t_verb const k_verbs[] = {
		{ "move", t_kind::move, t_verb::point },
		{ "left-down", t_kind::left_down, t_verb::point },
		{ "left-up", t_kind::left_up, t_verb::point },
		{ "right-down", t_kind::right_down, t_verb::point },
		{ "right-up", t_kind::right_up, t_verb::point },
		{ "key-down", t_kind::key_down, t_verb::name_of },
		{ "key-up", t_kind::key_up, t_verb::name_of },
		{ "type", t_kind::type, t_verb::name_of },
		{ "shot", t_kind::shot, t_verb::name_of },
		{ "close", t_kind::close, t_verb::nothing },
		{ "exit", t_kind::exit, t_verb::amount },
		{ "focus-lost", t_kind::focus_lost, t_verb::nothing },
		{ "focus-gained", t_kind::focus_gained, t_verb::nothing },
		{ "date", t_kind::date, t_verb::amount },
		{ "advance", t_kind::advance, t_verb::amount },
	};

	t_verb const* verb_named(std::string const& name)
	{
		for (t_verb const& verb : k_verbs)
		{
			if (name == verb.name)
				return &verb;
		}
		return nullptr;
	}

	t_verb const& verb_of(t_kind kind)
	{
		for (t_verb const& verb : k_verbs)
		{
			if (verb.kind == kind)
				return verb;
		}
		return k_verbs[0];
	}
}

bool parse_replay(std::string const& text, std::vector<t_replay_action>& actions, std::string& error)
{
	std::istringstream input(text);
	std::string        line;
	int                line_number = 0;
	std::uint32_t      previous = 0;

	actions.clear();
	while (std::getline(input, line))
	{
		std::vector<std::string> parts;

		++line_number;

		auto fail = [&](char const* why) {
			error = "line " + std::to_string(line_number) + ": " + why;
			return false;
		};

		if (!words(line, parts))
			return fail("a quote is not closed");
		if (parts.empty() || parts[0][0] == '#')
			continue;
		if (parts.size() < 2)
			return fail("a time and an action are needed");

		long long  time;
		bool const relative = parts[0][0] == '+';

		if (!number(relative ? parts[0].substr(1) : parts[0], time) || time < 0)
			return fail("the time is not a number of milliseconds");

		std::uint32_t const at = relative ? previous + static_cast<std::uint32_t>(time) : static_cast<std::uint32_t>(time);

		if (at < previous)
			return fail("the time goes back");
		previous = at;

		t_replay_action action;

		action.time = at;
		action.line = line_number;

		// "click" and "key" are two actions each.
		std::string  word = parts[1];
		t_verb const* second = nullptr;

		if (word == "click")
		{
			word = "left-down";
			second = verb_named("left-up");
		}
		else if (word == "key")
		{
			word = "key-down";
			second = verb_named("key-up");
		}

		t_verb const* verb = verb_named(word);

		if (verb == nullptr)
			return fail("no such action");
		action.kind = verb->kind;
		switch (verb->takes)
		{
		case t_verb::nothing:
			if (parts.size() != 2)
				return fail("this action takes nothing");
			break;
		case t_verb::point:
		{
			long long x;
			long long y;

			if (parts.size() != 4 || !number(parts[2], x) || !number(parts[3], y))
				return fail("x and y are expected");
			action.x = static_cast<int>(x);
			action.y = static_cast<int>(y);
			break;
		}
		case t_verb::name_of:
			if (verb->kind == t_kind::key_down && parts.size() == 4)
			{
				char*              end = nullptr;
				std::string const& typed = parts[3];

				if (typed.compare(0, 2, "U+") != 0 || typed.size() < 3)
					return fail("a typed character is U+ and its number in hexadecimal");
				action.typed = static_cast<std::uint32_t>(std::strtoul(typed.c_str() + 2, &end, 16));
				if (*end != 0 || action.typed > 0x10ffff)
					return fail("a typed character is U+ and its number in hexadecimal");
				parts.pop_back();
			}
			if (parts.size() != 3)
				return fail("one name is expected");
			action.name = parts[2];
			break;
		case t_verb::amount:
		{
			long long amount = 0;

			if (parts.size() > 3 || (parts.size() == 3 && !number(parts[2], amount)) || amount < 0
			    || (parts.size() == 2 && verb->kind != t_kind::exit))
				return fail("a number is expected");
			if (verb->kind == t_kind::date && at != 0)
				return fail("the date belongs at time 0");
			action.amount = amount;
			action.status = static_cast<int>(amount);
			break;
		}
		}
		actions.push_back(action);
		if (second != nullptr)
		{
			action.kind = second->kind;
			action.typed = 0;
			actions.push_back(action);
		}
	}
	return true;
}

std::string format_action(t_replay_action const& action)
{
	t_verb const& verb = verb_of(action.kind);
	std::string   line = std::to_string(action.time) + ' ' + verb.name;

	switch (verb.takes)
	{
	case t_verb::nothing:
		break;
	case t_verb::point:
		line += ' ' + std::to_string(action.x) + ' ' + std::to_string(action.y);
		break;
	case t_verb::name_of:
		line += action.name.find_first_of(" \t") != std::string::npos ? " \"" + action.name + '"' : ' ' + action.name;
		if (action.kind == t_kind::key_down && action.typed != 0)
		{
			char typed[16];

			std::snprintf(typed, sizeof(typed), " U+%04X", static_cast<unsigned>(action.typed));
			line += typed;
		}
		break;
	case t_verb::amount:
		line += ' ' + std::to_string(action.kind == t_kind::exit ? action.status : action.amount);
		break;
	}
	return line;
}
}
