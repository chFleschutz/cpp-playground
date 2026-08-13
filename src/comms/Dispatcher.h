#pragma once

#include <cstdio>
#include <format>
#include <functional>
#include <print>
#include <string_view>
#include <utility>
#include <variant>

#include "comms/ActionSink.h"
#include "comms/Actions.h"

#include "app/Editor.h"
#include "app/Network.h"
#include "app/Sim.h"
#include "app/Ui.h"

// Routes commands to subsystems, and owns them.
//
// The outer variant alternative is the address, so routing is a compile time switch: no
// registry, no std::function, no lookup, and no way to give one command two owners - the
// type system rules that out before the program runs.
//
// This is the one place that knows every subsystem. No subsystem knows Dispatcher; they
// see only ActionSink.
class Dispatcher : public ActionSink
{
public:
	using Tracer = std::function<void(std::string_view command, std::string_view subsystem, int depth)>;

	// Subsystems are constructed with *this as their sink. Base subobjects are complete
	// before any member is initialised, so the ActionSink reference they capture is valid.
	Dispatcher() : m_sim{ *this }, m_editor{ *this }, m_network{ *this }, m_ui{ *this } {}

	void setTracer(Tracer tracer) { m_tracer = std::move(tracer); }

	auto sim() -> Sim& { return m_sim; }
	auto editor() -> Editor& { return m_editor; }
	auto network() -> Network& { return m_network; }
	auto ui() -> Ui& { return m_ui; }

private:
	struct DepthGuard
	{
		explicit DepthGuard(Dispatcher& dispatcher) : m_dispatcher{ dispatcher } { ++m_dispatcher.m_depth; }
		~DepthGuard() { --m_dispatcher.m_depth; }

		DepthGuard(const DepthGuard&) = delete;
		auto operator=(const DepthGuard&) -> DepthGuard& = delete;

		Dispatcher& m_dispatcher;
	};

	void dispatch(Action action) override
	{
		// synchronous dispatch means a command that sends a command runs on the same stack,
		// so a cycle would run out of stack rather than looping visibly
		if (m_depth > s_maxDepth)
		{
			std::fflush(stdout);	// keep stderr behind stdout
			std::println(stderr, "[dispatch] depth {} exceeded at '{}', dropping - look for a command cycle",
				s_maxDepth, commandName(action));
			return;
		}

		if (m_tracer)
			m_tracer(commandName(action), subsystemName(action), m_depth);

		const DepthGuard guard{ *this };
		std::visit([this](const auto& subsystemAction) { route(subsystemAction); }, action);
	}

	// One overload per subsystem. Add an alternative to Action without a matching route()
	// and this stops compiling - the set of destinations is closed and checked.
	void route(const SimAction& action) { m_sim.handle(action); }
	void route(const EditorAction& action) { m_editor.handle(action); }
	void route(const NetworkAction& action) { m_network.handle(action); }
	void route(const UiAction& action) { m_ui.handle(action); }

	// declared before the subsystems so they are live even if a subsystem constructor ever
	// starts dispatching
	Tracer m_tracer;
	int m_depth = 0;

	Sim m_sim;
	Editor m_editor;
	Network m_network;
	Ui m_ui;

	static constexpr int s_maxDepth = 16;
};
