#pragma once
#include <cstddef>
#include <string_view>

#include <litmus/details/fixed_string.hpp>

namespace litmus_type_name_detail
{
	// GCC can omit qualifiers for types in the signature function's enclosing namespace.
	template <typename T>
	consteval auto signature()
	{
#if defined(_MSC_VER) && !defined(__clang__)
		return std::string_view{__FUNCSIG__};
#elif defined(__clang__) || defined(__GNUC__)
		return std::string_view{__PRETTY_FUNCTION__};
#else
#error Type names require MSVC, Clang or GCC
#endif
	}

#if defined(_MSC_VER) && !defined(__clang__)
	inline constexpr std::string_view void_marker{"<void>(void)"};
	inline constexpr std::string_view suffix{">(void)"};
	inline constexpr std::size_t type_offset = 1;
#else
	inline constexpr std::string_view void_marker{"= void]"};
	inline constexpr std::string_view suffix{"]"};
	inline constexpr std::size_t type_offset = 2;
#endif

	constexpr auto copy_name(std::string_view spelling, char* output = nullptr) noexcept -> std::size_t
	{
		std::size_t size{};
		for(std::size_t i = 0; i < spelling.size(); ++i)
		{
#if defined(_MSC_VER) && !defined(__clang__)
			auto const remaining = spelling.substr(i);
			constexpr std::string_view struct_tag{"struct "};
			constexpr std::string_view class_tag{"class "};
			if(remaining.starts_with(struct_tag))
			{
				i += struct_tag.size() - 1;
				continue;
			}
			if(remaining.starts_with(class_tag))
			{
				i += class_tag.size() - 1;
				continue;
			}
#endif
			auto const character = spelling[i];
			if(character == '>' && i != 0 && spelling[i - 1] == ' ') --size;
			if(output) output[size] = character;
			++size;
			if(character == ',' && i + 1 < spelling.size() && spelling[i + 1] == ' ') ++i;
		}
		return size;
	}
} // namespace litmus_type_name_detail

namespace litmus::inline internal
{
	template <typename T>
	[[nodiscard]] consteval auto type_name() noexcept
	{
		using namespace litmus_type_name_detail;
		constexpr auto probe  = signature<void>();
		constexpr auto marker = probe.rfind(void_marker);
		static_assert(marker != std::string_view::npos && marker + void_marker.size() == probe.size(),
					  "unexpected compiler type signature");
		constexpr auto start = marker + type_offset;
		constexpr auto full	 = signature<T>();
		static_assert(full.size() > start + suffix.size() && full.ends_with(suffix),
					  "unexpected compiler type signature");
		constexpr auto spelling = full.substr(start, full.size() - start - suffix.size());
		fixed_string<copy_name(spelling)> name{};
		copy_name(spelling, name.buf);
		return name;
	}
} // namespace litmus::inline internal
