#pragma once

#include <string_view>

// Human readable type name, resolved at compile time.
// typeid(T).name() is either mangled (clang) or spelled "struct Foo" (msvc),
// neither of which reads well in a message trace.
template <typename T>
constexpr auto typeName() -> std::string_view
{
#if defined(__clang__) || defined(__GNUC__)
	constexpr std::string_view signature = __PRETTY_FUNCTION__;	// auto typeName() [T = Foo]
	constexpr std::string_view prefix = "T = ";
	const auto start = signature.find(prefix) + prefix.size();
	const auto end = signature.rfind(']');
#elif defined(_MSC_VER)
	constexpr std::string_view signature = __FUNCSIG__;			// auto __cdecl typeName<struct Foo>(void)
	constexpr std::string_view prefix = "typeName<";
	const auto start = signature.find(prefix) + prefix.size();
	const auto end = signature.rfind('>');
#else
	constexpr std::string_view signature = "?";
	const size_t start = std::string_view::npos;
	const size_t end = std::string_view::npos;
#endif

	if (end == std::string_view::npos || start >= end)
		return signature;

	auto name = signature.substr(start, end - start);

	// msvc keeps the elaborated type specifier
	for (const std::string_view tag : { "struct ", "class ", "enum ", "union " })
	{
		if (name.starts_with(tag))
		{
			name.remove_prefix(tag.size());
			break;
		}
	}

	return name;
}
