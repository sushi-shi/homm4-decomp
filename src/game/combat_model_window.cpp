#include "precompiled.h"
#include "combat_model_window.h"

#include <string>

#include "actor_sequence.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "combat_actor.h"
#include "combat_actor_model.h"
#include "combat_actor_model_cache.h"
#include "creature_traits.h"
#include "enum_operators.h"
#include "format_string.h"
#include "hero.h"
#include "idle_processor.h"
#include "paint_surface.h"
#include "random.h"

// One creature of the window.
class t_combat_actor_display : public t_unsaved_combat_actor, public t_idle_processor
{
public:
	t_combat_actor_display(t_cached_ptr<t_combat_actor_model> model, t_screen_point position, t_window* window);

	t_screen_point get_screen_point() const
	{
		return m_screen_point;
	}
	virtual void on_idle();

protected:
	void invalidate();
	void set_action(t_combat_actor_action_id action);

	t_combat_actor_action_id       m_action;
	int                            m_repeat_count; // how often the images of the action are still to be shown
	t_screen_point                 m_screen_point;
	t_window*                      m_window;
	t_cached_ptr<t_actor_sequence> m_sequences[k_combat_actor_action_count]; // those shown so far, so they stay in memory
}; // SIZE(t_combat_actor_display, 0x148)

namespace
{
	// The terrains of all towns in one size.
	class t_backdrop_cache_set
	{
	public:
		t_backdrop_cache_set(double scale);

		t_cached_ptr<t_bitmap_group> get(t_town_type town_type) const;
		double                       get_scale() const
		{
			return m_scale;
		}

	private:
		double               m_scale;
		t_bitmap_group_cache m_caches[k_town_type_count];
	}; // SIZE(t_backdrop_cache_set, 0x38)
}

VA(0x00604000, 0x1e8)
t_backdrop_cache_set::t_backdrop_cache_set(double scale)
{
	std::string name;
	t_town_type town_type;

	m_scale = scale;
	for (town_type = k_town_life; town_type < k_town_type_count; enum_incr(town_type))
	{
		name = "control.creature_model.";
		name += k_town_keyword[town_type];
		m_caches[town_type] = t_bitmap_group_cache(name, scale);
	}
}

VA(0x006051c0, 0x25)
inline t_cached_ptr<t_bitmap_group> t_backdrop_cache_set::get(t_town_type town_type) const
{
	return m_caches[town_type].get();
}

VA(0x00605070, 0x143)
static t_cached_ptr<t_bitmap_group> get_backdrop(t_town_type town_type, double scale)
{
	static std::vector<t_backdrop_cache_set> cache_sets;
	int                                      i;

	for (i = 0; i < cache_sets.size(); i++)
	{
		if (scale == cache_sets[i].get_scale())
			break;
	}
	if (i == cache_sets.size())
		cache_sets.push_back(t_backdrop_cache_set(scale));
	return cache_sets[i].get(town_type);
}

VA(0x006041f0, 0x220)
t_combat_actor_display::t_combat_actor_display(t_cached_ptr<t_combat_actor_model> model, t_screen_point position,
                                               t_window* window)
	: t_unsaved_combat_actor(NULL, model, k_combat_actor_action_wait, k_direction_southwest), t_idle_processor(0, k_minimum_idle_delay)
{
	m_screen_point = position;
	m_window = window;
	set_current_direction(k_direction_southwest);
	if (has_action(k_combat_actor_action_base_frame))
		m_sequences[k_combat_actor_action_base_frame]
			= get_cache(k_combat_actor_action_base_frame, get_current_direction()).get();
	set_action(k_combat_actor_action_wait);
}

// Shows the next image of the action. After the last one the creature stands still for a moment,
// unless it walks, and the action begins again as often as set_action has said. Then comes another:
// walking has three parts, all others are followed by waiting, and what follows on waiting is left
// to chance.
VA(0x006044a0, 0x580)
void t_combat_actor_display::on_idle()
{
	int                      frame = get_current_frame_num() + 1;
	int                      frame_count = get_frame_count();
	t_combat_actor_action_id action = get_current_action();
	t_combat_actor_action_id next_action;

	if (frame < frame_count)
	{
		invalidate();
		set_current_frame_num(frame);
		invalidate();
		return;
	}
	if (action != k_combat_actor_action_prewalk && action != k_combat_actor_action_walk
	    && action != k_combat_actor_action_base_frame && has_action(k_combat_actor_action_base_frame))
	{
		invalidate();
		set_current_action(k_combat_actor_action_base_frame);
		invalidate();
		return;
	}
	if (--m_repeat_count > 0)
	{
		invalidate();
		if (get_current_action() == k_combat_actor_action_base_frame && has_action(m_action))
			set_current_action(m_action);
		set_current_frame_num(0);
		invalidate();
		return;
	}
	switch (action)
	{
	case k_combat_actor_action_prewalk:
		set_action(k_combat_actor_action_walk);
		return;
	case k_combat_actor_action_walk:
		set_action(k_combat_actor_action_postwalk);
		return;
	}
	switch (random(1, 10))
	{
	case 1:
		next_action = k_combat_actor_action_block;
		break;
	case 2:
		next_action = k_combat_actor_action_cast_spell;
		break;
	case 3:
		next_action = k_combat_actor_action_fidget;
		break;
	case 4:
		next_action = k_combat_actor_action_flinch;
		break;
	case 5:
		next_action = k_combat_actor_action_melee;
		break;
	case 6:
		next_action = k_combat_actor_action_ranged;
		break;
	case 7:
		next_action = k_combat_actor_action_wait;
		break;
	default:
		next_action = k_combat_actor_action_prewalk;
		break;
	}
	if (m_action != k_combat_actor_action_wait)
		next_action = k_combat_actor_action_wait;
	if (!has_action(next_action))
		next_action = k_combat_actor_action_wait;
	set_action(next_action);
}

void t_combat_actor_display::invalidate()
{
	t_screen_rect rect;

	rect = get_shadow_rect(0) + m_screen_point;
	m_window->invalidate(rect);
	rect = get_rect(0) + m_screen_point;
	m_window->invalidate(rect);
}

VA(0x00604a20, 0x2eb)
void t_combat_actor_display::set_action(t_combat_actor_action_id action)
{
	m_action = action;
	invalidate();
	if (!has_action(action))
		set_current_action(k_combat_actor_action_base_frame);
	else
	{
		set_current_action(action);
		m_sequences[action] = get_cache(action, get_current_direction()).get();
	}
	invalidate();
	switch (action)
	{
	case k_combat_actor_action_wait: // for two seconds
		m_repeat_count = (get_frames_per_second() * 2 + get_frame_count() - 1) / get_frame_count();
		break;
	case k_combat_actor_action_walk: // for six seconds
		m_repeat_count = (get_frames_per_second() * 6 + get_frame_count() - 1) / get_frame_count();
		break;
	default:
		m_repeat_count = 1;
		break;
	}
	set_delay(1000 / get_frames_per_second());
}

VA(0x00604d10, 0x9d)
t_combat_model_window::t_combat_model_window(t_screen_rect const& rect, t_window* parent)
	: t_window(rect, k_opaque, parent)
{
	initialize();
}

VA(0x00604f10, 0x160)
t_combat_model_window::t_combat_model_window(t_screen_rect const& rect, t_window* parent, t_creature_type type)
	: t_window(rect, k_opaque, parent)
{
	initialize();
	set(type);
}

VA(0x00605260, 0x159)
t_combat_model_window::t_combat_model_window(t_screen_rect const& rect, t_window* parent, t_hero const& hero)
	: t_window(rect, k_opaque, parent)
{
	initialize();
	set(hero);
}

static t_bitmap_group_cache layout_cache("control.creature_model");

VA(0x006054d0, 0x18f)
void t_combat_model_window::initialize()
{
	t_screen_rect rect;

	m_layout = layout_cache.get();
	rect = m_layout->find("1_of_1")->get_rect();

	double scale = double(get_width()) / rect.width();

	m_scale = double(get_height()) / rect.height();
	if (scale < m_scale)
		m_scale = scale;
	if (m_scale > 1.0)
		m_scale = 1.0;
}

VA(0x00605660, 0x15d)
void t_combat_model_window::set(t_creature_type type)
{
	m_backdrop = get_backdrop(get_traits(type).alignment, m_scale);
	set(get_combat_actor_model(type, m_scale), 3);
}

VA(0x006057c0, 0x123)
void t_combat_model_window::set(t_town_type town_type)
{
	m_backdrop = get_backdrop(town_type, m_scale);
}

void t_combat_model_window::set(t_hero const& hero)
{
	m_backdrop = get_backdrop(hero.get_alignment(), m_scale);
	set(hero.get_combat_model(m_scale), 1);
}

VA(0x006058f0, 0x577)
void t_combat_model_window::set(t_cached_ptr<t_combat_actor_model> model, int count)
{
	t_abstract_cache<t_actor_sequence> cache;
	t_screen_rect                      rect;
	t_screen_rect                      place;
	t_cached_ptr<t_actor_sequence>     sequence;
	std::string                        name;
	t_screen_point                     position;
	int                                footprint_size = model->get_footprint_size();

	m_actors.clear();

	t_combat_actor_action_id action;

	if (model->has_action(k_combat_actor_action_walk, k_direction_southwest))
		action = k_combat_actor_action_walk;
	else
		action = k_combat_actor_action_wait;

	cache = model->get_sequence_cache(action, k_direction_southwest);
	sequence = cache.get();
	rect = sequence->get_rect();

	int footprint_height = footprint_size * 16 * m_scale; // a cell is 16 pixels high
	int actor_count;

	// As many creatures as fit into the window.
	for (actor_count = count; actor_count > 1; actor_count--)
	{
		name = format_string("1_of_%i", actor_count);

		place = m_layout->find(name)->get_rect();

		if (place.width() * m_scale < rect.width())
			continue;
		if (place.height() * m_scale >= rect.height())
			break;
	}
	for (int i = 1; i <= actor_count; i++)
	{
		name = format_string("%i_of_%i", i, actor_count);

		place = m_layout->find(name)->get_rect();

		position.x = (place.left + place.right) * m_scale / 2;
		position.y = (place.top + place.bottom) * m_scale / 2 + rect.height() / 2 - footprint_height;
		m_actors.push_back(new t_combat_actor_display(model, position, this));
	}

	m_backdrop_origin = (get_client_rect().size() - m_backdrop->get_rect().size()) / 2;
	invalidate();
}

VA(0x00605e70, 0x1cf)
void t_combat_model_window::paint(t_paint_surface& surface)
{
	t_screen_rect                                    rect = surface.get_rect();
	t_shared_ptr<t_abstract_bitmap<unsigned short> > bitmap = surface.get_bitmap();
	int                                              i;

	if (m_backdrop != NULL)
	{
		t_bitmap_layer const& layer = **m_backdrop->begin();

		layer.draw_to(rect - m_backdrop_origin, *bitmap);
	}
	for (i = 0; i < m_actors.size(); i++)
		m_actors[i]->draw_shadow_to(0, *bitmap, m_actors[i]->get_screen_point() - rect.top_left());
	for (i = 0; i < m_actors.size(); i++)
		m_actors[i]->draw_to(0, *bitmap, m_actors[i]->get_screen_point() - rect.top_left());
}
