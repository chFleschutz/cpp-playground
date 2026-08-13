#pragma once

#include <cstdint>
#include <print>
#include <string>
#include <string_view>
#include <variant>

#include "comms/ActionSink.h"
#include "comms/Actions.h"

// Both a sender and a receiver. A button click turns into one command and the ui forgets
// about it.
class Ui
{
public:
	explicit Ui(ActionSink& actions) : m_actions{ actions } {}

	void handle(const UiAction& action)
	{
		std::visit([this](const auto& command) { apply(command); }, action.command);
	}

	void clickLoadLevel(std::string_view name) { m_actions.send(LoadLevel{ .name = std::string{ name } }); }
	void clickPause(bool paused) { m_actions.send(SetPaused{ .paused = paused }); }
	void clickSendChat(std::string_view text) { m_actions.send(SendChat{ .text = std::string{ text } }); }

private:
	void apply(const ShowNotification& command)
	{
		std::println("        [ui]      notification: {}", command.text);
	}

	void apply(const AddOutlinerRow& command)
	{
		++m_outlinerRows;
		std::println("        [ui]      outliner row {} for entity {}", m_outlinerRows, command.entityId);
	}

	void apply(const SetTitle& command)
	{
		std::println("        [ui]      title bar now reads '{}' ({} entities)", command.level, command.entityCount);
	}

	void apply(const SetPlayButton& command)
	{
		std::println("        [ui]      play button is now '{}'", command.paused ? "paused" : "running");
	}

	void apply(const EchoToUi& command)
	{
		m_actions.send(EchoToSim{ .hops = command.hops + 1 });
	}

	ActionSink& m_actions;
	uint32_t m_outlinerRows = 0;
};
