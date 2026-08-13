#pragma once

#include <print>
#include <string>
#include <string_view>
#include <variant>

#include "comms/ActionSink.h"
#include "comms/Actions.h"

// Decodes inbound traffic into commands. This is the case the whole layer exists for:
// a packet arrives, exactly one subsystem needs to act on it, and Network has no idea
// which one that is.
class Network
{
public:
	explicit Network(ActionSink& actions) : m_actions{ actions } {}

	void handle(const NetworkAction& action)
	{
		std::visit([this](const auto& command) { apply(command); }, action.command);
	}

	// called by the transport layer when bytes arrive
	void receivePacket(std::string_view payload)
	{
		std::println("        [network] decoding {} bytes", payload.size());

		m_actions.send(ApplyRemoteState{ .entityId = 2, .x = 9.0f, .y = 0.0f, .z = 9.0f });
		m_actions.send(ShowNotification{ .text = "server updated entity 2" });
	}

private:
	void apply(const SendChat& command)
	{
		std::println("        [network] transmitting chat: {}", command.text);
	}

	void apply(const AnnounceLevel& command)
	{
		std::println("        [network] telling the server we are on '{}'", command.name);
	}

	ActionSink& m_actions;
};
