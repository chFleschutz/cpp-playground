#pragma once

#include <array>
#include <cstdint>
#include <variant>

#include "comms/ActionSink.h"
#include "comms/Actions.h"

// Turns a level into spawn commands, then tells the two subsystems that care.
class Editor
{
public:
	explicit Editor(ActionSink& actions) : m_actions{ actions } {}

	void handle(const EditorAction& action)
	{
		std::visit([this](const auto& command) { apply(command); }, action.command);
	}

private:
	void apply(const LoadLevel& command)
	{
		// a real editor would parse a file, this one has three entities baked in
		const std::array<SpawnEntity, 3> contents{
			SpawnEntity{ .x = 0.0f, .y = 0.0f, .z = 0.0f },
			SpawnEntity{ .x = 1.0f, .y = 0.0f, .z = 2.0f },
			SpawnEntity{ .x = -3.0f, .y = 0.5f, .z = 4.0f },
		};

		for (const SpawnEntity& entity : contents)
			m_actions.send(entity);

		m_actions.send(SetTitle{ .level = command.name, .entityCount = static_cast<uint32_t>(contents.size()) });
		m_actions.send(AnnounceLevel{ .name = command.name });
	}

	ActionSink& m_actions;
};
