// SPDX-License-Identifier: GPL-3.0-only

#include "fill_launch_table.hpp"

#include "../../../loops/element_word.hpp"
#include "../../../loops/elementwise_launch.hpp"

#include <cstring>

namespace rexlib
{
namespace cuda
{

namespace
{

template <typename Word>
class fill_functor
{
public:
	fill_functor(void *data, Word value) noexcept
		: m_data(static_cast<char*>(data))
		, m_value(value)
	{
	}

	__device__ void operator()(
		const std::array<std::int64_t, 1> &offsets
	) const noexcept
	{
		*reinterpret_cast<Word*>(m_data + offsets[0]) = m_value;
	}

private:
	char *m_data;
	Word m_value;
};

template <typename Word>
void launch_fill(
	cudaStream_t stream,
	const launch_geometry &geometry,
	const flat_layout<1> &layout,
	void *data,
	const fill_value &value
)
{
	static_assert(sizeof(Word) <= sizeof(fill_value), "Too large a word.");

	Word word;
	std::memcpy(&word, value.data(), sizeof(Word));
	launch_elementwise(
		stream,
		geometry,
		layout,
		fill_functor<Word>(data, word)
	);
}

} // anonymous namespace

const fill_launch_table fill_launchers = {{
	&launch_fill<element_word_t<1>>,
	&launch_fill<element_word_t<2>>,
	&launch_fill<element_word_t<4>>,
	&launch_fill<element_word_t<8>>,
	&launch_fill<element_word_t<16>>
}};

} // namespace cuda
} // namespace rexlib
