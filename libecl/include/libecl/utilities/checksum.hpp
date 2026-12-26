/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * SPDX-FileCopyrightText: 2026 René Moll
 * SPDX-License-Identifier: MPL-2.0
 */

#ifndef LIBECL_UTILITIES_CHECKSUM_H
#define LIBECL_UTILITIES_CHECKSUM_H

#include <cstdint>
#include <span>

namespace libecl::utilities {

/*!
 * \brief Calculate the CRC-16/AUG-CCITT checksum of the given data.
 * \param data The input data to calculate the checksum for.
 * \return The computed CRC-16 checksum.
 *
 * Details (CRC-16/AUG-CCITT):
 * - Polynomial: 0x1021
 * - Initial value: 0x1D0F
 * - Input reflected: false
 * - Output reflected: false
 * - Final XOR value: 0x0000
 * - Check value for "123456789": 0xE5CC
 */
uint16_t crc16(std::span<const std::byte> data);

/*!
 * \brief Calculate the CRC-32/ISO-HDLC (Ethernet) checksum of the given data.
 * \param data The input data to calculate the checksum for.
 * \return The computed CRC-32 checksum.
 *
 * Details (CRC-32/ISO-HDLC):
 * - Polynomial: 0xEDB88320 (reversed)
 * - Initial value: 0xFFFFFFFF
 * - Input reflected: true
 * - Output reflected: true
 * - Final XOR value: 0xFFFFFFFF
 * - Check value for "123456789": 0xCBF43926
 */
uint32_t crc32(std::span<const std::byte> data);

}  // namespace libecl::utilities

#endif
