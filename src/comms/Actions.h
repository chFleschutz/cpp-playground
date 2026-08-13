#pragma once

#include <concepts>
#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

#include "utils/TypeName.h"

// Commands, grouped by the subsystem that carries them out. A command needs no tag and no
// registration: being an alternative of a subsystem's Commands variant is the whole
// declaration of who owns it.

// ---------------------------------------------------------------- Sim

struct SpawnEntity
{
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;
};

struct SetPaused
{
	bool paused = false;
};

struct ApplyRemoteState
{
	uint32_t entityId = 0;
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;
};

// demo only: one half of a deliberate cycle, see main.cpp
struct EchoToSim
{
	int hops = 0;
};

// ---------------------------------------------------------------- Editor

struct LoadLevel
{
	std::string name;
};

// ---------------------------------------------------------------- Network

struct SendChat
{
	std::string text;
};

struct AnnounceLevel
{
	std::string name;
};

// ---------------------------------------------------------------- Ui

struct ShowNotification
{
	std::string text;
};

struct AddOutlinerRow
{
	uint32_t entityId = 0;
};

struct SetTitle
{
	std::string level;
	uint32_t entityCount = 0;
};

struct SetPlayButton
{
	bool paused = false;
};

// demo only: the other half of the cycle
struct EchoToUi
{
	int hops = 0;
};

// ---------------------------------------------------------------- addresses

// One wrapper per subsystem. The outer alternative is the address, the inner variant is
// the exact command for that subsystem.

struct SimAction
{
	using Commands = std::variant<SpawnEntity, SetPaused, ApplyRemoteState, EchoToSim>;

	Commands command;
};

struct EditorAction
{
	using Commands = std::variant<LoadLevel>;

	Commands command;
};

struct NetworkAction
{
	using Commands = std::variant<SendChat, AnnounceLevel>;

	Commands command;
};

struct UiAction
{
	using Commands = std::variant<ShowNotification, AddOutlinerRow, SetTitle, SetPlayButton, EchoToUi>;

	Commands command;
};

using Action = std::variant<SimAction, EditorAction, NetworkAction, UiAction>;

// ---------------------------------------------------------------- routing

template <typename T, typename Variant>
inline constexpr bool isAlternative = false;

template <typename T, typename... Ts>
inline constexpr bool isAlternative<T, std::variant<Ts...>> = (std::same_as<T, Ts> || ...);

// how many subsystems accept this command - the constraint says exactly one
template <typename Cmd, typename ActionVariant>
inline constexpr size_t ownerCount = 0;

template <typename Cmd, typename... Subs>
inline constexpr size_t ownerCount<Cmd, std::variant<Subs...>> =
	(static_cast<size_t>(isAlternative<Cmd, typename Subs::Commands>) + ...);

// which subsystem wrapper a bare command belongs in
template <typename Cmd, typename ActionVariant>
struct OwnerOf;

template <typename Cmd, typename... Subs>
struct OwnerOf<Cmd, std::variant<Subs...>>
{
	static_assert(ownerCount<Cmd, std::variant<Subs...>> != 0,
		"this command is not listed in any subsystem's Commands variant");
	static_assert(ownerCount<Cmd, std::variant<Subs...>> < 2,
		"this command is listed by more than one subsystem, so it has no single owner");

	static constexpr size_t index = []
	{
		size_t found = 0;
		size_t i = 0;
		((isAlternative<Cmd, typename Subs::Commands> ? (found = i, ++i) : ++i), ...);
		return found;
	}();

	using type = std::variant_alternative_t<index, std::variant<Subs...>>;
};

template <typename Cmd>
using OwnerOfT = typename OwnerOf<std::remove_cvref_t<Cmd>, Action>::type;

// Wraps a bare command in the one address that accepts it. The call site names only the
// command - which subsystem receives it is resolved here, at compile time.
template <typename Cmd>
auto makeAction(Cmd command) -> Action
{
	return Action{ OwnerOfT<Cmd>{ .command = std::move(command) } };
}

// The constraint, checked over the whole set rather than only on the commands that happen
// to get sent: list a command under two subsystems and this fails to compile.
template <typename ActionVariant, typename Sub>
consteval auto commandsUniquelyOwned() -> bool
{
	return []<typename... Cmds>(const std::variant<Cmds...>*)
	{
		return ((ownerCount<Cmds, ActionVariant> == 1) && ...);
	}(static_cast<const typename Sub::Commands*>(nullptr));
}

template <typename ActionVariant>
consteval auto allCommandsUniquelyOwned() -> bool
{
	return []<typename... Subs>(const std::variant<Subs...>*)
	{
		return (commandsUniquelyOwned<ActionVariant, Subs>() && ...);
	}(static_cast<const ActionVariant*>(nullptr));
}

static_assert(allCommandsUniquelyOwned<Action>(),
	"every command must appear in exactly one subsystem's Commands variant");

// ---------------------------------------------------------------- naming

inline auto subsystemName(const Action& action) -> std::string_view
{
	return std::visit([](const auto& subsystemAction)
		{ return typeName<std::remove_cvref_t<decltype(subsystemAction)>>(); }, action);
}

inline auto commandName(const Action& action) -> std::string_view
{
	return std::visit([](const auto& subsystemAction)
		{
			return std::visit([](const auto& command)
				{ return typeName<std::remove_cvref_t<decltype(command)>>(); }, subsystemAction.command);
		}, action);
}
