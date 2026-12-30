// An event can give or take a material. A script has separate actions for giving and taking,
// so its quantities are always positive or zero.
#ifndef EDITOR_MATERIAL_RANGE_H
#define EDITOR_MATERIAL_RANGE_H

#include "material.h"
#include "static_vector.h"

struct t_material_range
{
	int minimum;
	int maximum;
};

template <int t_index>
struct t_material_limit
{
	enum
	{
		k_value = 99999
	};
};

template <>
struct t_material_limit<k_gold>
{
	enum
	{
		k_value = 9999999
	};
};

template <int t_index, bool t_signed>
class t_material_ranges : public t_material_ranges<t_index + 1, t_signed>
{
public:
	t_material_ranges()
	{
		t_material_range& range = (*this)[t_index];

		range.minimum = t_signed ? -t_material_limit<t_index>::k_value : 0;
		range.maximum = t_material_limit<t_index>::k_value;
	}
};

template <>
class t_material_ranges<k_material_count, false> : public t_static_vector<t_material_range, k_material_count>
{
};

template <>
class t_material_ranges<k_material_count, true> : public t_static_vector<t_material_range, k_material_count>
{
};

#endif
