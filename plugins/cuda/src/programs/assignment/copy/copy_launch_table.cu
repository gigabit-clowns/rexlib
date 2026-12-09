// SPDX-License-Identifier: GPL-3.0-only

#include "copy_launch_table.hpp"

#include "copy_support.hpp"

#include "../../../loops/element_word.hpp"
#include "../../../loops/elementwise_launch.hpp"
#include "../../../numerical/element_types.hpp"
#include "../../../numerical/load_store.hpp"

#include <rexlib/core/numerical/numerical_type_traits.hpp>

#include <utility>

namespace rexlib
{
namespace cuda
{

namespace
{

/// Moves an element as a word of its size.
template <typename Word>
class move_functor
{
public:
	move_functor(void *destination, const void *source) noexcept
		: m_destination(static_cast<char*>(destination))
		, m_source(static_cast<const char*>(source))
	{
	}

	__device__ void operator()(
		const std::array<std::int64_t, 2> &offsets
	) const noexcept
	{
		*reinterpret_cast<Word*>(m_destination + offsets[0]) =
			*reinterpret_cast<const Word*>(m_source + offsets[1]);
	}

private:
	char *m_destination;
	const char *m_source;
};

/// Converts an element from the storage type of the source to that of the
/// destination.
template <typename To, typename From>
class convert_functor
{
public:
	convert_functor(void *destination, const void *source) noexcept
		: m_destination(static_cast<char*>(destination))
		, m_source(static_cast<const char*>(source))
	{
	}

	__device__ void operator()(
		const std::array<std::int64_t, 2> &offsets
	) const noexcept
	{
		store(
			reinterpret_cast<To*>(m_destination + offsets[0]),
			convert<compute_type_t<To>>(
				load(reinterpret_cast<const From*>(m_source + offsets[1]))
			)
		);
	}

private:
	char *m_destination;
	const char *m_source;
};

template <typename Functor>
void launch_copy(
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<2> &layout,
	void *destination,
	const void *source
)
{
	launch_elementwise(
		stream,
		geometry,
		layout,
		Functor(destination, source)
	);
}

template <std::size_t To, std::size_t From>
constexpr copy_launcher make_copy_launcher() noexcept
{
	constexpr auto to = static_cast<numerical_type>(To);
	constexpr auto from = static_cast<numerical_type>(From);
	using native_to = typename native_type_of<to>::type;
	using native_from = typename native_type_of<from>::type;
	using storage_to = storage_type_t<to>;
	using storage_from = storage_type_t<from>;

	if constexpr (!copy_support<native_to, native_from>::value)
	{
		return nullptr;
	}
	else if constexpr (To == From)
	{
		return &launch_copy<
			move_functor<element_word_t<sizeof(storage_to)>>
		>;
	}
	else
	{
		return &launch_copy<convert_functor<storage_to, storage_from>>;
	}
}

template <std::size_t To, std::size_t... From>
constexpr std::array<copy_launcher, copy_type_count> make_copy_row(
	std::index_sequence<From...> /*sources*/
) noexcept
{
	return {{ make_copy_launcher<To, From>()... }};
}

template <std::size_t... To>
constexpr copy_launch_table make_copy_table(
	std::index_sequence<To...> /*destinations*/
) noexcept
{
	return {{
		make_copy_row<To>(std::make_index_sequence<copy_type_count>())...
	}};
}

} // anonymous namespace

const copy_launch_table copy_launchers =
	make_copy_table(std::make_index_sequence<copy_type_count>());

} // namespace cuda
} // namespace rexlib
