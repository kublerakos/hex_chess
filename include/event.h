#ifndef EVENT_H
#define EVENT_H

#include <vector>
#include <functional>
#include <stdarg.h>
#include <iostream>

template<typename... Args>
class event
{
private:
	std::vector<std::function<void(Args...)>> _handlers;

public:
	inline void addHandler(std::function<void(Args...)> handler)
	{
		_handlers.push_back(handler);
	}

	inline void raise(Args... event_params...) const
	{
		// (std::cout << ... << event_params) << "\n";
		for (auto& handler : _handlers)
			handler(event_params...);
	}

	inline const std::vector<std::function<void(Args...)>>& handlers() const
	{
		return _handlers;
	}
};

template<>
class event<void>
{
private:
	std::vector<std::function<void(void)>> _handlers;

public:
    inline void addHandler(std::function<void(void)> handler)
	{
		_handlers.push_back(handler);
	}

	inline void raise() const
	{
		for (auto& handler : _handlers)
			handler();
	}
	
	inline const std::vector<std::function<void(void)>>& handlers() const
	{
		return _handlers;
	}
};

#endif // EVENT_H