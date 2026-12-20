/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * SPDX-FileCopyrightText: 2025 René Moll
 * SPDX-License-Identifier: MPL-2.0
 */

#ifndef LIBECL_UTILITIES_BYTE_READER_H
#define LIBECL_UTILITIES_BYTE_READER_H

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <span>

namespace libecl::utilities {
/*!
 * \class ByteReader
 * \brief Helper to extract data from a byte based buffer.
 *
 * Given a data buffer, data can be extracted in-order from the unread part of the buffer. If any endian conversion is
 * needed, this will be taken care of.
 */
class ByteReader
{
public:
	/*!
	 * \brief Constructor.
	 * \param data_buffer Buffer to extract data from.
	 * \param endianness  Endianness of the data in \a data_buffer.
	 */
	constexpr ByteReader(std::span<const std::byte> data_buffer, std::endian endianness)
		: m_buffer{data_buffer}
		, m_data{data_buffer}
		, m_endianness{endianness}
	{
	}

	/*!
	 * \brief  Extract a single data element from the data buffer.
	 * \tparam T    Type of the data element to extract.
	 * \param  data Reference to a variable to store the extracted element.
	 * \return The current ByteReader instance.
	 * \post   Advances the internal offset counter such that the next read operation extracts the next data element.
	 */
	template <typename T>
	constexpr ByteReader& operator>>(T& data)
		requires(std::is_arithmetic_v<T>)
	{
		if (!can_fit<T>()) {
			skip(sizeof(T));
			return *this;
		}

		extract_value(data);
		m_data = m_data.subspan(sizeof(T));
		return *this;
	}

	/*!
	 * \brief Advance the internal offset to skip \a count bytes.
	 * \param count The number of bytes to skip (or the maximum available, whichever is smaller.)
	 */
	constexpr void skip(std::size_t count) noexcept
	{
		const auto max = std::min(count, m_data.size());
		m_data = m_data.subspan(max);
	}

	/*!
	 * \brief Returns the current read position within the buffer.
	 * \return The number of bytes read so far.
	 */
	[[nodiscard]] constexpr std::size_t position() const noexcept
	{
		return static_cast<std::size_t>(std::distance(m_buffer.data(), m_data.data()));
	}

	/*!
	 * \brief Sets the current read position within the buffer.
	 * \param position The position to seek to (or the maximum available, whichever is smaller.)
	 */
	constexpr void seek(std::size_t position) noexcept
	{
		const auto max = std::min(position, m_buffer.size());
		m_data = m_buffer.subspan(max);
	}

private:
	// NOLINTNEXTLINE(cppcoreguidelines-avoid-const-or-ref-data-members)
	const std::span<const std::byte> m_buffer;
	std::span<const std::byte> m_data;
	std::endian m_endianness;

	//! \brief Returns the number of bytes still available to extract.
	[[nodiscard]] constexpr std::size_t available_size() const noexcept
	{
		return m_data.size();
	}

	//! \brief Returns true if the requested type can fit in the available bytes, false otherwise.
	template <typename T>
	[[nodiscard]] constexpr bool can_fit() const noexcept
	{
		return available_size() >= sizeof(T);
	}

	/*!
	 * \brief  Extracts a element of the requested type with the correct endianness.
	 * \tparam T     Type of the data element to extract.
	 * \param  value Reference to a variable to store the extracted element.
	 * \note   Could use std::byteswap for integral types if available.
	 */
	template <typename T>
	constexpr void extract_value(T& value)
	{
		if constexpr (sizeof(T) == 1) {
			if constexpr (std::is_same_v<T, bool>) {
				uint8_t dummy = 0;
				// flawfinder: ignore
				std::memcpy(&dummy, m_data.data(), sizeof(T));
				value = (dummy != 0);
			} else {
				// flawfinder: ignore
				std::memcpy(&value, m_data.data(), sizeof(T));
			}
			return;
		}

		if (m_endianness == std::endian::native) {
			// Note: using memcpy here to copy directly from the buffer and start the object's lifetime.
			// flawfinder: ignore
			std::memcpy(&value, m_data.data(), sizeof(T));
		} else {
			auto value_representation = std::array<std::byte, sizeof(T)>{};
			// flawfinder: ignore
			std::memcpy(value_representation.data(), m_data.data(), sizeof(T));
			std::ranges::reverse(value_representation);
			value = std::bit_cast<T>(value_representation);
		}
	}
};
}  // namespace libecl::utilities

#endif
