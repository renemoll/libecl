/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * SPDX-FileCopyrightText: 2026 René Moll
 * SPDX-License-Identifier: MPL-2.0
 */

#include "libecl/utilities/checksum.hpp"

namespace libecl::utilities {

uint16_t crc16(std::span<const std::byte> data)
{
	// CRC-16/AUG-CCITT polynomial
	static constexpr uint16_t polynomial = 0x1021U;

	uint16_t crc = 0x1D0F;
	for (auto byte : data) {
		crc ^= static_cast<uint16_t>(static_cast<uint16_t>(byte) << 8U);
		for (int i = 0; i < 8; ++i) {
			if ((crc & 0x8000U) != 0) {
				crc = static_cast<uint16_t>(crc << 1U) ^ polynomial;
			} else {
				crc = static_cast<uint16_t>(crc << 1U);
			}
		}
	}
	return crc;
}

uint32_t crc32(std::span<const std::byte> data)
{
	// Ethernet CRC32 polynomial (reversed)
	static constexpr uint32_t polynomial = 0xEDB88320U;

	uint32_t crc = 0xFFFFFFFFU;
	for (auto byte : data) {
		crc ^= static_cast<uint32_t>(byte);
		for (int i = 0; i < 8; ++i) {
			if ((crc & 1U) != 0) {
				crc = crc >> 1U ^ polynomial;
			} else {
				crc >>= 1U;
			}
		}
	}

	return crc ^ 0xFFFFFFFFU;
}

}  // namespace libecl::utilities