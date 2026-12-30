#include "precompiled.h"
#include "caravan_set.h"

#include "town.h"

namespace
{
	// The comparisons that order the caravans of a set: by the destination first, then by the
	// owner, the day of arrival and the name of the place they come from.
	enum t_compare
	{
		k_less = -1,
		k_equal,
		k_greater
	};

	inline t_compare compare_arrivals(t_counted_ptr<t_caravan> const& left, t_counted_ptr<t_caravan> const& right)
	{
		int left_day = left->get_arrival_day();
		int right_day = right->get_arrival_day();

		if (left_day < right_day)
			return k_less;
		if (left_day > right_day)
			return k_greater;
		return k_equal;
	}

	// No object comes before any object, and objects go by their names. Two of the same name go
	// by where they lie in memory, the higher one first, so the caravans to one town stay
	// together.
	inline t_compare compare_objects(t_adventure_object const* left, t_adventure_object const* right)
	{
		if (left == NULL)
		{
			if (right == NULL)
				return k_equal;
			return k_less;
		}
		if (right == NULL)
			return k_greater;

		std::string left_name = left->get_name();
		std::string right_name = right->get_name();

		if (left_name < right_name)
			return k_less;
		if (left_name > right_name)
			return k_greater;
		if (left > right)
			return k_less;
		if (left < right)
			return k_greater;
		return k_equal;
	}

	VA(0x005b9e80, 0x199)
	inline t_compare compare_destinations(t_counted_ptr<t_caravan> const& left, t_counted_ptr<t_caravan> const& right)
	{
		return compare_objects(left->get_destination(), right->get_destination());
	}

	VA(0x005ba020, 0x196)
	inline t_compare compare_origins(t_counted_ptr<t_caravan> const& left, t_counted_ptr<t_caravan> const& right)
	{
		std::string left_name = left->get_origin_name();
		std::string right_name = right->get_origin_name();

		if (left_name < right_name)
			return k_less;
		else if (left_name > right_name)
			return k_greater;
		else
			return k_equal;
	}

	inline t_compare compare_players(t_counted_ptr<t_caravan> const& left, t_counted_ptr<t_caravan> const& right)
	{
		int left_player = left->get_owner_number();
		int right_player = right->get_owner_number();

		if (left_player < right_player)
			return k_less;
		if (left_player > right_player)
			return k_greater;
		return k_equal;
	}
}

VA(0x005b9df0, 0x83)
bool t_caravan_sorting_predicate::operator()(t_counted_ptr<t_caravan> const& left,
                                             t_counted_ptr<t_caravan> const& right) const
{
	t_compare result = compare_destinations(left, right);

	if (result == k_less)
		return true;
	if (result == k_greater)
		return false;
	result = compare_players(left, right);
	if (result == k_less)
		return true;
	if (result == k_greater)
		return false;
	result = compare_arrivals(left, right);
	if (result == k_less)
		return true;
	if (result == k_greater)
		return false;
	if (compare_origins(left, right) == k_less)
		return true;
	return false;
}

// The caravan that stands before all others to the town.
VA(0x005ba2f0, 0x10a)
t_caravan_set::iterator t_caravan_set::get_lower_bound_of_destination(t_town* town)
{
	return lower_bound(new t_caravan(town->get_map(), -1, NULL, town, k_no_player_number));
}

VA(0x005ba400, 0x10a)
t_caravan_set::const_iterator t_caravan_set::get_lower_bound_of_destination(t_town* town) const
{
	return lower_bound(new t_caravan(town->get_map(), -1, NULL, town, k_no_player_number));
}
