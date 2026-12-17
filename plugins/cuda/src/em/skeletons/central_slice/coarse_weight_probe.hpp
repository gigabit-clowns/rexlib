// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <rexlib/core/dispatch/program_cache.hpp>
#include <rexlib/core/dispatch/program_cache_key.hpp>
#include <rexlib/core/numerical/numerical_type.hpp>
#include <rexlib/em/ops/parameters/gridding_profile.hpp>
#include <rexlib/em/ops/parameters/weight_precision.hpp>

#include <cstddef>
#include <memory>

namespace rexlib
{
namespace cuda
{

/**
 * @brief What the linear filtering of a device's textures was measured to
 * do to the weights of the 8 voxels around a point.
 *
 * em::weight_precision::coarse lets each weight differ from the exact one
 * by up to 2^-6. The coordinates of an extraction add up to 2^-12 to that
 * by rounding when they are offset into the prepared volume, so a device
 * passes when every weight it applied is within 2^-6 - 2^-12.
 */
struct coarse_weight_probe
{
	/// The largest difference between a weight the device applied and the
	/// exact one, for a point of the probe's lattice.
	double largest_error;

	/// Whether the largest difference is within what coarse allows.
	bool passes;
};

/// The largest difference coarse allows the device's weights, less what
/// the coordinates of an extraction add: 2^-6 - 2^-12.
constexpr double coarse_weight_limit = 1.0 / 64.0 - 1.0 / 4096.0;

/**
 * @brief Measure the weights the linear filtering of a device applies.
 *
 * Reads, through a @ref volume_texture like those of the extraction, a
 * delta at the points of a lattice of 513 fractions along each axis in
 * each of the 8 cells around it, and compares each read with the exact
 * weight. Blocks the host until the device is done.
 *
 * @param ordinal The device.
 * @return coarse_weight_probe What was measured.
 *
 * @throws std::bad_alloc If the device has no memory for the probe.
 * @throws error If a call to CUDA failed.
 */
coarse_weight_probe probe_coarse_weights(int ordinal);

/**
 * @brief The key of the measurement of a device in program_cache.
 */
class coarse_weight_probe_key final
	: public program_cache_key
{
public:
	/**
	 * @brief Construct the key of a device.
	 *
	 * @param ordinal The device.
	 */
	explicit coarse_weight_probe_key(int ordinal) noexcept;

	std::size_t hash() const noexcept override;
	bool equals(const program_cache_key &other) const noexcept override;

private:
	int m_ordinal;
};

/**
 * @brief Get the measurement of a device from the cache, measuring and
 * keeping it when missing.
 *
 * @param cache The cache, or null to measure every time.
 * @param ordinal The device.
 * @return std::shared_ptr<const coarse_weight_probe> The measurement.
 *
 * @throws As probe_coarse_weights.
 */
std::shared_ptr<const coarse_weight_probe> find_coarse_weight_probe(
	program_cache *cache,
	int ordinal
);

/**
 * @brief Tell whether a program can read a volume with the weights of the
 * hardware's linear filter.
 *
 * It can when it is asked for coarse weights with the linear window in
 * complex64 and the device passed the probe. Probes the device the first
 * time, for a cache.
 *
 * @param precision The precision of the weights the operation asks for.
 * @param profile The profile of its window.
 * @param real_type The real type of its volume.
 * @param cache The cache that keeps the probe, or null.
 * @param ordinal The device.
 * @return bool Whether it can.
 */
bool can_use_coarse_weights(
	em::weight_precision precision,
	em::gridding_profile profile,
	numerical_type real_type,
	program_cache *cache,
	int ordinal
);

} // namespace cuda
} // namespace rexlib
