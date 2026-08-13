#pragma once

#include <utility>

#include "comms/Actions.h"

// All a subsystem sees of the outside world: somewhere to post an action.
//
// Subsystems depend on this, never on Dispatcher, which is what keeps the include graph
// acyclic - Dispatcher knows every subsystem, no subsystem knows Dispatcher.
class ActionSink
{
public:
	ActionSink() = default;
	virtual ~ActionSink() = default;

	ActionSink(const ActionSink&) = delete;
	auto operator=(const ActionSink&) -> ActionSink& = delete;

	// The call site names only the command. Which subsystem it is addressed to is deduced
	// from the Action variant, so there is no name of a sibling subsystem anywhere.
	template <typename Cmd>
	void send(Cmd command) { dispatch(makeAction(std::move(command))); }

private:
	virtual void dispatch(Action action) = 0;
};
