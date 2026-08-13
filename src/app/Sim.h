#pragma once

#include <cstdint>
#include <variant>
#include <vector>

#include "comms/ActionSink.h"
#include "comms/Actions.h"

// Owns the world state. Has never heard of Editor, Network or Ui - it names commands, and
// the Action variant is what says where they land.
class Sim
{
public:
	explicit Sim(ActionSink& actions) : m_actions{ actions } {}

	// The one entry point for everything addressed to Sim. Add a command to
	// SimAction::Commands without adding an apply() overload and this stops compiling.
	void handle(const SimAction& action)
	{
		std::visit([this](const auto& command) { apply(command); }, action.command);
	}

	auto entityCount() const -> size_t { return m_entities.size(); }
	auto isPaused() const -> bool { return m_paused; }

private:
	struct Entity
	{
		uint32_t id = 0;
		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;
	};

	void apply(const SpawnEntity& command)
	{
		const auto id = m_nextId++;
		m_entities.push_back(Entity{ .id = id, .x = command.x, .y = command.y, .z = command.z });

		m_actions.send(AddOutlinerRow{ .entityId = id });
	}

	void apply(const SetPaused& command)
	{
		if (m_paused == command.paused)
			return;	// no change, so nothing worth telling anyone

		m_paused = command.paused;
		m_actions.send(SetPlayButton{ .paused = m_paused });
	}

	void apply(const ApplyRemoteState& command)
	{
		for (Entity& entity : m_entities)
		{
			if (entity.id == command.entityId)
			{
				entity.x = command.x;
				entity.y = command.y;
				entity.z = command.z;
				return;
			}
		}

		// the server knows about an entity we do not, so make it
		m_entities.push_back(Entity{ .id = command.entityId, .x = command.x, .y = command.y, .z = command.z });
		m_actions.send(AddOutlinerRow{ .entityId = command.entityId });
	}

	void apply(const EchoToSim& command)
	{
		m_actions.send(EchoToUi{ .hops = command.hops + 1 });
	}

	ActionSink& m_actions;
	std::vector<Entity> m_entities;
	uint32_t m_nextId = 1;
	bool m_paused = false;
};
