// Follows the progress of something that takes time, such as reading a map.
#ifndef PROGRESS_HANDLER_H
#define PROGRESS_HANDLER_H

class t_progress_handler
{
public:
	t_progress_handler()
	{
		m_progress = 0;
		m_maximum = 0;
	}
	virtual ~t_progress_handler();

	void increment(int amount)
	{
		if (amount != 0)
		{
			m_progress += amount;
			update_progress();
		}
	}
	void increment_maximum(int amount)
	{
		if (amount != 0)
		{
			m_maximum += amount;
			update_progress();
		}
	}
	void set_maximum(int maximum)
	{
		if (maximum != m_maximum)
		{
			m_maximum = maximum;
			update_progress();
		}
	}

protected:
	virtual void update_progress();

	int m_progress;
	int m_maximum;
}; // SIZE(t_progress_handler, 0xc)

#endif
