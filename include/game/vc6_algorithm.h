// The algorithms of the standard library whose result the standard leaves open, done as the library of Visual
// C++ 6.0 did them. The original game was built with that library, and what it left open shows: which of two
// equal elements a sort puts first, which of two equally near points a path search takes first, and in which
// order a shuffle draws its random numbers. Another library decides each of these in another way.
//
// They are written from what the functions of the original program do, step for step: the same comparisons in
// the same order and the same moves, so that they also end the same way with a comparison that is no order.
//
//   vc6_sort            std::sort
//   vc6_push_heap       std::push_heap
//   vc6_pop_heap        std::pop_heap
//   t_vc6_priority_queue std::priority_queue
//   vc6_random_shuffle  std::random_shuffle with a generator
//
// std::stable_sort, std::lower_bound and the other searches have only one right result and stay the library's.
#ifndef VC6_ALGORITHM_H
#define VC6_ALGORITHM_H

#include <algorithm>
#include <functional>
#include <iterator>
#include <vector>

#include "fixed_ints.h"

// Ranges up to this length are sorted by insertion.
i32 const k_vc6_sort_insertion_limit = 16;

// Moves the value down from the position to its place among the sorted elements before it. It does not look
// for the start of the range: the caller knows that an element which is not greater comes first.
//
//   2 4 7 9 [5]  ->  2 4 5 7 9
template <class t_iterator, class t_value, class t_less>
inline void vc6_insert_before(t_iterator position, t_value value, t_less less)
{
	t_iterator previous = position;

	while (less(value, *--previous))
	{
		*position = *previous;
		position = previous;
	}
	*position = value;
}

template <class t_iterator, class t_less>
inline void vc6_insertion_sort(t_iterator first, t_iterator last, t_less less)
{
	if (first == last)
		return;
	for (t_iterator next = first; ++next != last;)
	{
		typename std::iterator_traits<t_iterator>::value_type value = *next;

		if (less(value, *first))
		{
			// The smallest so far: everything moves up by one.
			std::copy_backward(first, next, next + 1);
			*first = value;
		}
		else
			vc6_insert_before(next, value, less);
	}
}

// The middle one of three values.
template <class t_value, class t_less>
inline t_value vc6_median(t_value left, t_value middle, t_value right, t_less less)
{
	if (less(left, middle))
	{
		if (less(middle, right))
			return middle;
		return less(left, right) ? right : left;
	}
	if (less(left, right))
		return left;
	return less(middle, right) ? right : middle;
}

// Splits the range around the median of its first, middle and last element until every part has at most
// k_vc6_sort_insertion_limit elements. The parts are then in their places, but not sorted inside.
//
//   first        low               last
//   | < pivot ... | ... > pivot ... |      elements equal to the pivot stay on the side where they are
template <class t_iterator, class t_less>
void vc6_sort_parts(t_iterator first, t_iterator last, t_less less)
{
	while (last - first > k_vc6_sort_insertion_limit)
	{
		typedef typename std::iterator_traits<t_iterator>::value_type t_value;

		t_value    pivot = vc6_median<t_value, t_less>(*first, *(first + (last - first) / 2), *(last - 1), less);
		t_iterator low = first;
		t_iterator high = last;

		while (true)
		{
			while (less(*low, pivot))
				++low;
			do
				--high;
			while (less(pivot, *high));
			if (high <= low)
				break;
			std::iter_swap(low, high);
			++low;
		}
		// The shorter part first, the longer one in this loop.
		if (last - low <= low - first)
		{
			vc6_sort_parts(low, last, less);
			last = low;
		}
		else
		{
			vc6_sort_parts(first, low, less);
			first = low;
		}
	}
}

template <class t_iterator, class t_less>
void vc6_sort(t_iterator first, t_iterator last, t_less less)
{
	if (last - first <= k_vc6_sort_insertion_limit)
	{
		vc6_insertion_sort(first, last, less);
		return;
	}
	vc6_sort_parts(first, last, less);
	vc6_insertion_sort(first, first + k_vc6_sort_insertion_limit, less);
	for (t_iterator next = first + k_vc6_sort_insertion_limit; next != last; ++next)
	{
		typename std::iterator_traits<t_iterator>::value_type value = *next;

		vc6_insert_before(next, value, less);
	}
}

template <class t_iterator>
inline void vc6_sort(t_iterator first, t_iterator last)
{
	vc6_sort(first, last, std::less<typename std::iterator_traits<t_iterator>::value_type>());
}

// A heap: element i is not less than its children 2i + 1 and 2i + 2, so the greatest is the first.
//
//          0
//      1       2
//    3   4   5   6

// Moves the value up from the hole towards the top while its parent is less.
template <class t_iterator, class t_value, class t_less>
inline void vc6_heap_move_up(t_iterator first, i32 hole, i32 top, t_value value, t_less less)
{
	for (i32 parent = (hole - 1) / 2; top < hole && less(*(first + parent), value); parent = (hole - 1) / 2)
	{
		*(first + hole) = *(first + parent);
		hole = parent;
	}
	*(first + hole) = value;
}

// The last element is new. The others are a heap.
template <class t_iterator, class t_less>
inline void vc6_push_heap(t_iterator first, t_iterator last, t_less less)
{
	typename std::iterator_traits<t_iterator>::value_type value = *(last - 1);

	vc6_heap_move_up(first, i32(last - first) - 1, 0, value, less);
}

// The first element goes to the end, and the others are a heap again. The hole at the top first moves down
// to the bottom, always to the greater child (to the left one if neither is less), and only then the element
// that stood at the end moves up from there.
template <class t_iterator, class t_less>
inline void vc6_pop_heap(t_iterator first, t_iterator last, t_less less)
{
	if (last - first < 2)
		return;

	typename std::iterator_traits<t_iterator>::value_type value = *(last - 1);
	i32                                                    count = i32(last - first) - 1;
	i32                                                    hole = 0;
	i32                                                    child = 2;

	*(last - 1) = *first;
	for (; child < count; child = 2 * child + 2)
	{
		if (less(*(first + child), *(first + (child - 1))))
			--child;
		*(first + hole) = *(first + child);
		hole = child;
	}
	if (child == count)
	{
		*(first + hole) = *(first + (child - 1));
		hole = child - 1;
	}
	vc6_heap_move_up(first, hole, 0, value, less);
}

template <class t_type, class t_container = std::vector<t_type>,
          class t_less = std::less<typename t_container::value_type> >
class t_vc6_priority_queue
{
public:
	typedef typename t_container::value_type value_type;
	typedef typename t_container::size_type  size_type;

	explicit t_vc6_priority_queue(t_less const& less = t_less())
		: comp(less)
	{
	}

	bool empty() const
	{
		return c.empty();
	}
	size_type size() const
	{
		return c.size();
	}
	value_type const& top() const
	{
		return c.front();
	}
	void push(value_type const& value)
	{
		c.push_back(value);
		vc6_push_heap(c.begin(), c.end(), comp);
	}
	void pop()
	{
		vc6_pop_heap(c.begin(), c.end(), comp);
		c.pop_back();
	}

protected:
	t_container c;
	t_less      comp;
};

// Each element after the first changes places with one of those before it, never with itself: the generator
// is asked for a number below 1, then below 2 and so on. So the second element always changes places with the
// first, and not every order is possible.
template <class t_iterator, class t_generator>
inline void vc6_random_shuffle(t_iterator first, t_iterator last, t_generator& generator)
{
	if (first == last)
		return;

	i32 count = 1;

	for (t_iterator next = first; ++next != last; ++count)
		std::iter_swap(next, first + generator(count));
}

#endif
