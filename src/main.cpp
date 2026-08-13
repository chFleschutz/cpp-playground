#include <print>
#include <string_view>
#include <variant>
#include <vector>

#include "comms/ActionSink.h"
#include "comms/Actions.h"
#include "comms/Dispatcher.h"

#include "app/Sim.h"

namespace
{
	void banner(std::string_view title)
	{
		std::println("");
		std::println("=== {} ===", title);
	}

	auto makeTracer() -> Dispatcher::Tracer
	{
		return [](std::string_view command, std::string_view subsystem, int depth)
		{
			std::println("{:{}}{} -> {}", "", depth * 2, command, subsystem);
		};
	}

	// A test double for the whole outside world. ActionSink has one virtual, so faking
	// everything a subsystem can talk to costs six lines.
	class RecordingSink : public ActionSink
	{
	public:
		auto recorded() const -> const std::vector<Action>& { return m_actions; }

	private:
		void dispatch(Action action) override { m_actions.push_back(std::move(action)); }

		std::vector<Action> m_actions;
	};

	void demoCompileTimeRouting()
	{
		// Nothing here runs - the point is that all of it is settled by the compiler.
		static_assert(std::same_as<OwnerOfT<SpawnEntity>, SimAction>);
		static_assert(std::same_as<OwnerOfT<LoadLevel>, EditorAction>);
		static_assert(std::same_as<OwnerOfT<SendChat>, NetworkAction>);
		static_assert(std::same_as<OwnerOfT<AddOutlinerRow>, UiAction>);

		static_assert(ownerCount<SpawnEntity, Action> == 1);
		static_assert(allCommandsUniquelyOwned<Action>());

		// and the checker really does catch a violation - two subsystems both claiming
		// SpawnEntity is rejected, which is the constraint stated as a compile time test
		struct FirstClaim { using Commands = std::variant<SpawnEntity>; Commands command; };
		struct SecondClaim { using Commands = std::variant<SpawnEntity>; Commands command; };
		static_assert(!allCommandsUniquelyOwned<std::variant<FirstClaim, SecondClaim>>());

		std::println("SpawnEntity    -> {}", typeName<OwnerOfT<SpawnEntity>>());
		std::println("LoadLevel      -> {}", typeName<OwnerOfT<LoadLevel>>());
		std::println("SendChat       -> {}", typeName<OwnerOfT<SendChat>>());
		std::println("AddOutlinerRow -> {}", typeName<OwnerOfT<AddOutlinerRow>>());
		std::println("all resolved by the compiler, zero runtime lookup");
	}

	void demoRecursionGuard()
	{
		Dispatcher app;
		app.setTracer(makeTracer());

		// Sim echoes to Ui, Ui echoes back to Sim. With synchronous dispatch this is a
		// stack overflow waiting to happen, so the dispatcher counts depth and cuts it.
		app.send(EchoToSim{ .hops = 0 });

		std::println("still here - the guard cut the cycle instead of blowing the stack");
	}

	void demoIsolation()
	{
		// One subsystem and a fake sink. No dispatcher, no editor, no network, no ui, no
		// globals to reset between runs.
		RecordingSink sink;
		Sim sim{ sink };

		// drive it by handing it its own action type directly
		sim.handle(SimAction{ .command = SpawnEntity{ .x = 1.0f, .y = 2.0f, .z = 3.0f } });
		sim.handle(SimAction{ .command = SpawnEntity{ .x = 4.0f, .y = 5.0f, .z = 6.0f } });
		sim.handle(SimAction{ .command = SetPaused{ .paused = true } });
		sim.handle(SimAction{ .command = SetPaused{ .paused = true } });	// already paused, so no second command

		std::println("sim sent {} commands with the rest of the app absent:", sink.recorded().size());
		for (const Action& action : sink.recorded())
			std::println("  {} -> {}", commandName(action), subsystemName(action));

		std::println("entityCount={} isPaused={}  <- what a unit test would assert on",
			sim.entityCount(), sim.isPaused());
	}
}

int main()
{
	// Wiring is a single object. Each subsystem holds an ActionSink& and nothing else:
	// no pointers to siblings, no singleton, no include of a sibling header.
	Dispatcher app;
	app.setTracer(makeTracer());

	banner("1. ui -> editor -> sim -> ui");
	app.ui().clickLoadLevel("town");

	banner("2. network -> sim  (the original problem)");
	app.network().receivePacket("state:2 9 0 9");

	banner("3. ui -> network, ui -> sim -> ui");
	app.ui().clickSendChat("hello");
	app.ui().clickPause(true);

	banner("4. where each command is addressed");
	demoCompileTimeRouting();

	banner("5. recursion guard");
	demoRecursionGuard();

	banner("6. sim, alone");
	demoIsolation();
}
