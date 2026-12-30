// The patrol of an army, a hero or a random monster on the editor's map.
//
// Evidence: the type information has the class with three functions, and the window
// t_patrol_info_pane. The other names are ours.
#ifndef EDITOR_PATROLLER_H
#define EDITOR_PATROLLER_H

#include <memory>
#include <streambuf>

// The panel and the map reader use the same bounds. The starting radius of a
// guard also identifies an army without a patrol of its own in version 4.
//
//   radius in the file    -1   0   1   2   3   4   5   6  ...  40  41
//   guard                  .   .   3   3   3   4   5   .   .    .   .
//   wander                 oo  .   3   3   3   4   5   6  ...  40   .
//
// The number below is the radius that the editor takes, oo no limit, and a dot an error. The slider
// has the place 41 for no limit.
int const k_min_patrol_radius = 3;
int const k_max_guard_radius = 5;
int const k_max_wander_radius = 40;
int const k_unlimited_patrol_radius = -1;
int const k_default_guard_radius = 5;

class t_editor_patrol_info
{
public:
	enum t_type // each is one less than in t_patrol_type of the game, whose first is that of no patrol
	{
		k_type_guard,
		k_type_wander,

		k_type_count
	};

	t_editor_patrol_info(t_type type, int radius)
		: m_type(type), m_radius(radius)
	{
	}

	int get_radius() const // -1 without a limit, only for one who wanders
	{
		return m_radius;
	}
	t_type get_type() const
	{
		return m_type;
	}

private:
	t_type m_type;
	int    m_radius;
}; // SIZE(t_editor_patrol_info, 0x8)

class t_editor_patroller
{
public:
	virtual t_editor_patrol_info const*         get_patrol_info() const = 0; // NULL without a patrol
	virtual std::auto_ptr<t_editor_patrol_info> release_patrol_info() = 0;
	virtual void                                set_patrol_info(std::auto_ptr<t_editor_patrol_info> info) = 0;

protected:
	~t_editor_patroller()
	{
	}
}; // SIZE(t_editor_patroller, 0x4)

// The reader raises a radius of 1 or 2 to k_min_patrol_radius and keeps k_unlimited_patrol_radius.
bool read(std::streambuf& stream, t_editor_patrol_info& info);
bool write(std::streambuf& stream, t_editor_patrol_info const& info);

#endif
